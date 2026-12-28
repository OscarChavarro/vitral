import { IOException } from "../../../../../java/io/IOException.js";
import { Logger } from "../../../common/logging/Logger.js";
import { ImageOperations } from "../../../media/image/ImageOperations.js";
import { MipmapSizes } from "../../../media/image/MipmapSizes.js";
import { RGBAImageCompressed } from "../../../media/image/RGBAImageCompressed.js";
import { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.image.dds.ImagePersistenceDds`.

Reads the pictures of `.dds` files level by level, from the largest one to the
smallest one, so that only one of them is in memory: compressed in blocks, of
plain colors, of half floats, or of floats. The rows are in the order of the
file.

The methods that open a `java.io.File` are in the class of the same name of
`@vitral/fs`; here the bytes come from any `PersistenceElement`.
*/
export class ImagePersistenceDds {
    // The kinds of pixels that it gives
    /** Red, green, blue and alpha, a byte each, whatever the order in the file. */
    public static readonly COLORS = 0;
    public static readonly GRAY = 1;
    /** DXT1. */
    public static readonly BLOCKS_1 = 2;
    /** DXT3. */
    public static readonly BLOCKS_2 = 3;
    /** DXT5. */
    public static readonly BLOCKS_3 = 4;
    /** Four half floats. */
    public static readonly HALF_FLOATS = 5;
    public static readonly FLOATS = 6;

    private static readonly UNKNOWN = -1;
    private static readonly LARGEST_SIDE = 16384;
    private static readonly LARGEST_LEVEL_COUNT = 15;
    private static readonly LAYER_COUNT_OF_CUBE = 6;

    /// OWN: closed in `close`, and when another one is opened.
    private element: PersistenceElement | null = null;
    private path = "";
    private format = ImagePersistenceDds.UNKNOWN;
    private width = 0;
    private height = 0;
    private levelCount = 0;
    private layerCount = 0;
    private level = 0;
    private layer = 0;
    // Only for the plain colors
    private fileBytesPerPixel = 0;
    private readonly masks: number[] = [0, 0, 0, 0];

    /** Closes the source of bytes (the destructor of the C++ port). */
    public close(): void {
        if (this.element !== null) {
            try {
                this.element.close();
            } catch (error) {
                // Nothing was being written
                if (!(error instanceof IOException)) throw error;
            }
            this.element = null;
        }
    }

    private static findFormat(code: number): number {
        const kind = 0x545844; // "DXT"
        if ((code & 0xffffff) === kind) {
            const number = (code >>> 24) - 48;
            if (number === 1) {
                return ImagePersistenceDds.BLOCKS_1;
            }
            if (number === 2 || number === 3) {
                return ImagePersistenceDds.BLOCKS_2;
            }
            return number === 4 || number === 5 ? ImagePersistenceDds.BLOCKS_3 : ImagePersistenceDds.UNKNOWN;
        }
        // The numbers of the formats of Direct3D 9
        const fourHalves = 113;
        const oneFloat = 114;
        if (code === fourHalves) {
            return ImagePersistenceDds.HALF_FLOATS;
        }
        return code === oneFloat ? ImagePersistenceDds.FLOATS : ImagePersistenceDds.UNKNOWN;
    }

    private readHeader(element: PersistenceElement): boolean {
        const wordCount = 32;
        const headerSize = 124;
        const signature = 0x20534444; // "DDS "
        const withCode = 4;
        const withAlpha = 1;
        const cube = 0x200;
        const words: number[] = [];
        for (let i = 0; i < wordCount; i++) {
            words.push(element.readUInt32LE());
        }
        if (
            words[0] !== signature ||
            words[1] !== headerSize ||
            words[3]! < 1 ||
            words[4]! < 1 ||
            words[3]! > ImagePersistenceDds.LARGEST_SIDE ||
            words[4]! > ImagePersistenceDds.LARGEST_SIDE ||
            words[7]! > ImagePersistenceDds.LARGEST_LEVEL_COUNT
        ) {
            return false;
        }
        this.height = words[3]!;
        this.width = words[4]!;
        this.levelCount = words[7]! < 1 ? 1 : words[7]!;
        this.layerCount = (words[28]! & cube) !== 0 ? ImagePersistenceDds.LAYER_COUNT_OF_CUBE : 1;
        if ((words[20]! & withCode) !== 0) {
            this.format = ImagePersistenceDds.findFormat(words[21]!);
            return this.format !== ImagePersistenceDds.UNKNOWN;
        }
        const bits = words[22]!;
        if (bits !== 8 && bits !== 16 && bits !== 24 && bits !== 32) {
            return false;
        }
        this.format = bits === 8 ? ImagePersistenceDds.GRAY : ImagePersistenceDds.COLORS;
        this.fileBytesPerPixel = bits / 8;
        for (let i = 0; i < 4; i++) {
            this.masks[i] = i < 3 || (words[20]! & withAlpha) !== 0 ? words[23 + i]! : 0;
        }
        return true;
    }

    /**
    @param name of the picture, for the messages
    @return false if it can not be read (reported to the `Logger`)
    */
    /// OWN: `newElement`: closed in `close`, or when another one is opened, also when this gives false.
    public open(newElement: PersistenceElement | null, name: string): boolean {
        this.path = name;
        this.close();
        this.element = newElement;
        this.level = 0;
        this.layer = 0;
        if (newElement === null) {
            return false;
        }
        let correct: boolean;
        try {
            correct = this.readHeader(newElement);
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            correct = false;
        }
        if (!correct) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "ImagePersistenceDds.open",
                this.path + " is damaged, or it is of a kind that is not known",
            );
        }
        return correct;
    }

    public getFormat(): number {
        return this.format;
    }

    public isCompressed(): boolean {
        return (
            this.format === ImagePersistenceDds.BLOCKS_1 ||
            this.format === ImagePersistenceDds.BLOCKS_2 ||
            this.format === ImagePersistenceDds.BLOCKS_3
        );
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getLevelCount(): number {
        return this.levelCount;
    }

    /** 6 for a cube, or 1. */
    public getLayerCount(): number {
        return this.layerCount;
    }

    private static takeColor(pixel: number, mask: number, otherwise: number): number {
        if (mask === 0) {
            return otherwise;
        }
        let value = (pixel & mask) >>> 0;
        let largest = mask;
        while ((largest & 1) === 0) {
            largest >>>= 1;
            value >>>= 1;
        }
        return Math.trunc((value * 255) / largest) & 0xff;
    }

    /**
    The next level: all the ones of the first side of a cube go before the ones of the second.
    @return its bytes, or null if there are no more, or the file is cut short (then it is reported to the `Logger`)
    */
    /// OWN (return): new array, or null; the caller holds it.
    public readLevel(): Uint8Array | null {
        if (this.element === null || this.layer >= this.layerCount) {
            return null;
        }
        const levelWidth = MipmapSizes.computeSide(this.width, this.level);
        const levelHeight = MipmapSizes.computeSide(this.height, this.level);
        const pixelCount = levelWidth * levelHeight;
        let size = pixelCount;
        if (this.isCompressed()) {
            size =
                Math.floor((levelWidth + 3) / 4) *
                Math.floor((levelHeight + 3) / 4) *
                (this.format === ImagePersistenceDds.BLOCKS_1 ? 8 : 16);
        } else if (this.format === ImagePersistenceDds.HALF_FLOATS) {
            size *= 8;
        } else if (this.format !== ImagePersistenceDds.GRAY) {
            size *= 4;
        }
        // The plain colors are read at the end, and then they go to their places from the first one
        const colors = this.format === ImagePersistenceDds.COLORS;
        const fileSize = colors ? pixelCount * this.fileBytesPerPixel : size;
        const start = size - fileSize;
        let bytes: Uint8Array | null = null;
        try {
            // An array can not have the 2^31 bytes of the largest one of half floats
            if (size <= 0x7fffffff) {
                bytes = new Uint8Array(size);
                this.element.readBytes(bytes, start, fileSize);
            }
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            bytes = null;
        }
        if (bytes === null) {
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.readLevel", this.path + " is cut short");
            return null;
        }
        for (let i = 0; colors && i < pixelCount; i++) {
            let pixel = 0;
            for (let j = 0; j < this.fileBytesPerPixel; j++) {
                pixel |= bytes[start + i * this.fileBytesPerPixel + j]! << (8 * j);
            }
            for (let j = 0; j < 4; j++) {
                bytes[4 * i + j] = ImagePersistenceDds.takeColor(pixel, this.masks[j]!, j === 3 ? 255 : 0);
            }
        }
        this.level++;
        if (this.level === this.levelCount) {
            this.level = 0;
            this.layer++;
        }
        return bytes;
    }

    /// OWN (return): new object, or null if it can not be read; the caller holds it.
    private readCompressedLevel(): RGBAImageCompressed | null {
        const compressions = [
            RGBAImageCompressed.COMPRESSION_DXT1,
            RGBAImageCompressed.COMPRESSION_DXT3,
            RGBAImageCompressed.COMPRESSION_DXT5,
        ];
        const levelWidth = MipmapSizes.computeSide(this.width, this.level);
        const levelHeight = MipmapSizes.computeSide(this.height, this.level);
        const bytes = this.readLevel();
        if (bytes === null) {
            return null;
        }
        /// OWN: returned to the caller.
        const image = new RGBAImageCompressed();
        const compression = compressions[this.format - ImagePersistenceDds.BLOCKS_1]!;
        return image.initCompressed(levelWidth, levelHeight, compression, bytes) ? image : null;
    }

    /// OWN (return): new object, or null if it can not be read; the caller holds it.
    private readColorLevel(): RGBAImageUncompressed | null {
        const levelWidth = MipmapSizes.computeSide(this.width, this.level);
        const levelHeight = MipmapSizes.computeSide(this.height, this.level);
        const bytes = this.readLevel();
        if (bytes === null) {
            return null;
        }
        /// OWN: returned to the caller.
        const image = new RGBAImageUncompressed();
        image.init(levelWidth, levelHeight);
        const pixelsRef = image.getRawImageDirectBuffer();
        if (this.format === ImagePersistenceDds.COLORS) {
            pixelsRef.set(bytes);
            return image;
        }
        for (let i = 0; i < bytes.length; i++) {
            pixelsRef.fill(bytes[i]!, 4 * i, 4 * i + 3);
            pixelsRef[4 * i + 3] = 255;
        }
        return image;
    }

    /**
    A picture compressed with DXT1, DXT3 or DXT5 and all the smaller versions that its file has, so that a texture
    gets them compressed.
    @return from the largest version to the smallest one; none if it is not such a picture or it is cut short
    (reported to the `Logger`)
    */
    /// OWN: `newElement`: closed here.
    /// OWN (return): new elements; the caller holds them.
    public static importLevels(newElement: PersistenceElement, name: string): RGBAImageCompressed[] {
        const levels: RGBAImageCompressed[] = [];
        const reader = new ImagePersistenceDds();
        try {
            if (!reader.open(newElement, name)) {
                return levels;
            }
            if (!reader.isCompressed()) {
                Logger.reportMessage(
                    null,
                    Logger.ERROR,
                    "ImagePersistenceDds.importLevels",
                    name + " is not compressed",
                );
                return levels;
            }
            for (let i = 0; i < reader.levelCount; i++) {
                const image = reader.readCompressedLevel();
                if (image === null) {
                    return [];
                }
                levels.push(image);
            }
        } finally {
            reader.close();
        }
        return levels;
    }

    /**
    The picture without its smaller versions, or the first side of a cube, as it is in the file.
    @return a `RGBAImageCompressed`, or a `RGBAImageUncompressed` if the file has plain colors or grays; null if it
    has floats or it can not be read (reported to the `Logger`)
    */
    /// OWN: `newElement`: closed here.
    /// OWN (return): new object, or null; the caller holds it.
    public static importImage(
        newElement: PersistenceElement,
        name: string,
    ): RGBAImageCompressed | RGBAImageUncompressed | null {
        const reader = new ImagePersistenceDds();
        try {
            if (!reader.open(newElement, name)) {
                return null;
            }
            if (reader.isCompressed()) {
                return reader.readCompressedLevel();
            }
            if (reader.format === ImagePersistenceDds.COLORS || reader.format === ImagePersistenceDds.GRAY) {
                return reader.readColorLevel();
            }
        } finally {
            reader.close();
        }
        Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceDds.importImage", name + " is of floats");
        return null;
    }

    /**
    The same picture, decompressed here if it was compressed. The first row of the file is at the start of the memory,
    so a texture made of it has the same coordinates as one made of the picture of `importImage`.
    */
    /// OWN: `newElement`: closed here.
    /// OWN (return): new object, or null; the caller holds it.
    public static importRGBA(newElement: PersistenceElement, name: string): RGBAImageUncompressed | null {
        const image = ImagePersistenceDds.importImage(newElement, name);
        return image instanceof RGBAImageCompressed ? ImageOperations.decompress(image) : image;
    }
}
