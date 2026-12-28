import type { PersistenceElement } from "../../PersistenceElement.js";
import { Logger } from "../../../common/logging/Logger.js";
import { RGBAImageHDRUncompressed } from "../../../media/image/RGBAImageHDRUncompressed.js";
import { HalfFloatMipmaps } from "../../../media/image/HalfFloatMipmaps.js";
import { _ExrHuffmanDecoder } from "./_ExrHuffmanDecoder.js";
import { _ExrWaveletDecoder } from "./_ExrWaveletDecoder.js";
import { _ExrLibraryReader } from "./_ExrLibraryReader.js";

/**
Port of `vsdk.toolkit.io.image.exr.ImagePersistenceExr`.

Reads the OpenEXR pictures (`.exr`). The components of the images are half
precision floating point numbers (see `HalfFloatMipmaps`), and an image without
the channel `A` is opaque. The image has the pixels that the file has (its data
window), whatever their place in the picture (its display window).

This class itself reads the pictures of one part, in rows, with channels of 16
bits (`R`, `G`, `B` and perhaps `A`), without compression or with the one that
is called PIZ, a block of rows at a time. All the others need the OpenEXR
library (`isLibraryAvailable`), which this port does not have: other
compressions, tiles, several parts, channels of 32 bits, grays, or luminance
and chroma.

The method that opens a `java.io.File` is in the class of the same name of
`@vitral/fs`.
*/
export class ImagePersistenceExr {
    private width = 0;
    private height = 0;
    private compression = -1;
    private readonly channels: number[] = [];
    private readonly huffman = new _ExrHuffmanDecoder();
    private constructor(private readonly element: PersistenceElement) {}

    /** Until a byte 0. */
    private readName(): string {
        let name = "";
        for (let i = 0; i < 256; i++) {
            const code = this.element.readUInt8();
            if (!code) return name;
            name += String.fromCharCode(code);
        }
        throw new Error("Overlong EXR attribute name");
    }

    private readHeader(): boolean {
        const input = this.element;
        if (input.readUInt32LE() !== 0x01312f76 || input.readUInt32LE() !== 2) return false;
        for (let name = this.readName(); name; name = this.readName()) {
            this.readName();
            const size = input.readInt32LE();
            if (size < 0) return false;
            const end = input.position() + size;
            if (name === "channels") {
                for (let channel = this.readName(); channel; channel = this.readName()) {
                    if (this.channels.length >= 16 || input.readInt32LE() !== 1) return false;
                    input.skip(4);
                    if (input.readInt32LE() !== 1 || input.readInt32LE() !== 1) return false;
                    this.channels.push(["R", "G", "B", "A"].indexOf(channel));
                }
            } else if (name === "dataWindow") {
                const bounds = [input.readInt32LE(), input.readInt32LE(), input.readInt32LE(), input.readInt32LE()];
                if (bounds.some((value) => Math.abs(value) > 8192)) return false;
                this.width = bounds[2]! - bounds[0]! + 1;
                this.height = bounds[3]! - bounds[1]! + 1;
            } else if (name === "compression") this.compression = input.readUInt8();
            if (input.position() > end) return false;
            input.seek(end);
        }
        return (
            this.width > 0 &&
            this.height > 0 &&
            this.width <= 8192 &&
            this.height <= 8192 &&
            this.channels.some((place) => place >= 0 && place < 3) &&
            (this.compression === 0 || this.compression === 4)
        );
    }

    private decodePiz(bytes: Uint8Array, rows: number, values: Uint16Array): boolean {
        if (bytes.length < 4) return false;
        const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
        const first = view.getUint16(0, true),
            last = view.getUint16(2, true);
        let pos = 4;
        const numbers = [0];
        for (let i = first; i <= last; i++) {
            if (pos >= bytes.length || i >= 8192) return false;
            const marks = bytes[pos++]!;
            for (let j = 0; j < 8; j++) if (marks & (1 << j) && (i || j)) numbers.push(8 * i + j);
        }
        if (pos + 4 > bytes.length) return false;
        const size = view.getUint32(pos, true);
        pos += 4;
        if (pos + size > bytes.length || !this.huffman.decode(bytes.subarray(pos, pos + size), values)) return false;
        const count = this.width * rows;
        for (let i = 0; i < this.channels.length; i++) {
            _ExrWaveletDecoder.decode(
                values.subarray(i * count, (i + 1) * count),
                this.width,
                rows,
                numbers.length - 1,
            );
        }
        for (let i = 0; i < values.length; i++) values[i] = numbers[values[i]!] ?? 0;
        return true;
    }

    private readImage(): RGBAImageHDRUncompressed | null {
        if (!this.readHeader()) return null;
        const blockRows = this.compression === 4 ? 32 : 1;
        this.element.skip(8 * Math.ceil(this.height / blockRows));
        const image = new RGBAImageHDRUncompressed();
        image.allocate(this.width, this.height);
        const pixels = image.getRawImageDirectBuffer();
        if (!this.channels.includes(3)) {
            for (let i = 3; i < pixels.length; i += 4) pixels[i] = HalfFloatMipmaps.ONE;
        }
        for (let row = 0; row < this.height; row += blockRows) {
            const rows = Math.min(blockRows, this.height - row);
            this.element.readInt32LE();
            const size = this.element.readInt32LE();
            const count = this.width * rows * this.channels.length;
            if (size < 0 || size > count * 2) return null;
            const bytes = new Uint8Array(size);
            this.element.readBytes(bytes, 0, size);
            const values = new Uint16Array(count);
            const plain = size === count * 2;
            if (plain) {
                for (let i = 0; i < count; i++) values[i] = bytes[2 * i]! | (bytes[2 * i + 1]! << 8);
            } else if (this.compression !== 4 || !this.decodePiz(bytes, rows, values)) return null;
            for (let y = 0; y < rows; y++) {
                for (let channel = 0; channel < this.channels.length; channel++) {
                    const place = this.channels[channel]!;
                    if (place < 0) continue;
                    const start = (plain ? y * this.channels.length + channel : channel * rows + y) * this.width;
                    for (let x = 0; x < this.width; x++)
                        pixels[((row + y) * this.width + x) * 4 + place] = values[start + x]!;
                }
            }
        }
        return image;
    }

    /** @return true if Vitral has the OpenEXR library: false in this port */
    public static isLibraryAvailable(): boolean {
        return _ExrLibraryReader.isAvailable();
    }

    /**
    @param element at the start of the picture; it has to be seekable
    @param name of the picture, for the message
    */
    /// BORROW: `element`: valid during the call.
    /// OWN (return): new object, or null if it is damaged or of another kind (reported to the `Logger`); the caller
    /// holds it.
    public static importRGBAHDR(element: PersistenceElement, name: string): RGBAImageHDRUncompressed | null {
        const reason = ["The file can not be read twice"];
        const start = element.position();
        /// OWN: returned to the caller.
        let image: RGBAImageHDRUncompressed | null = null;
        try {
            image = new ImagePersistenceExr(element).readImage();
        } catch {
            // It is cut short, or a name of the header is too long
            image = null;
        }
        if (image === null && element.isSeekable()) {
            element.seek(start);
            image = _ExrLibraryReader.readImage(element, name, reason);
        }
        if (image === null) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "ImagePersistenceExr.importRGBAHDR",
                "It is damaged, or it is not an OpenEXR picture of a known kind: " + name + " (" + reason[0]! + ")",
            );
        }
        return image;
    }
}
