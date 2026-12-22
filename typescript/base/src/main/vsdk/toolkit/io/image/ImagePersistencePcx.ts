import { IOException } from "../../../../java/io/IOException.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { RGBColorPalette } from "../../media/palette/RGBColorPalette.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Writes an image of 256 indexed colors as a PCX file (version 5, one plane of 8 bits, run length encoded), as the
screenshots of the Doom engine: the header of HEADER_SIZE bytes, each index alone (an index with its two high bits
set goes after a run of 1, 0xC1), then PALETTE_MARKER and the 256 colors of the palette, 3 bytes each.
*/
export class ImagePersistencePcx {
    public static readonly HEADER_SIZE = 128;
    public static readonly PALETTE_MARKER = 0x0c;
    public static readonly COLORS = 256;

    /**
    16 bits, little endian
    */
    private static addShort(bytes: ArrayList<number>, value: number): void {
        bytes.add(value & 0xff);
        bytes.add((value >> 8) & 0xff);
    }

    private static addZeros(bytes: ArrayList<number>, count: number): void {
        for (let i = 0; i < count; i++) {
            bytes.add(0);
        }
    }

    /**
    A component of a color, from 0.0 to 1.0, as a byte
    */
    private static toByte(component: number): number {
        const value = Math.trunc(component * 255.0 + 0.5);
        return value < 0 ? 0 : value > 255 ? 255 : value;
    }

    /**
    Writes the image of width x height indexes, row by row, with the first COLORS colors of the palette. Throws
    IOException when a write fails.

    The bytes of the file are put together, then written at once
    */
    public static exportIndexedImage(
        out: PersistenceElement,
        indexes: ArrayList<number>,
        width: number,
        height: number,
        palette: RGBColorPalette,
    ): void {
        const bytes = new ArrayList<number>();
        // The header: the identifier, the version 5, the run length encoding and 8 bits for each pixel
        bytes.add(0x0a);
        bytes.add(5);
        bytes.add(1);
        bytes.add(8);
        // The window (from 0, 0 to width - 1, height - 1) and the resolution
        ImagePersistencePcx.addShort(bytes, 0);
        ImagePersistencePcx.addShort(bytes, 0);
        ImagePersistencePcx.addShort(bytes, width - 1);
        ImagePersistencePcx.addShort(bytes, height - 1);
        ImagePersistencePcx.addShort(bytes, 1);
        ImagePersistencePcx.addShort(bytes, 1);
        // The palette of the EGA, a reserved byte, one plane, the bytes of a line, a palette of colors and the filler
        ImagePersistencePcx.addZeros(bytes, 48);
        bytes.add(0);
        bytes.add(1);
        ImagePersistencePcx.addShort(bytes, width);
        ImagePersistencePcx.addShort(bytes, 2);
        ImagePersistencePcx.addZeros(bytes, 58);
        for (let i = 0; i < width * height; i++) {
            const index = indexes.get(i) & 0xff;
            if ((index & 0xc0) === 0xc0) {
                bytes.add(0xc1);
            }
            bytes.add(index);
        }
        bytes.add(ImagePersistencePcx.PALETTE_MARKER);
        for (let i = 0; i < ImagePersistencePcx.COLORS; i++) {
            const color = i < palette.size() ? palette.getColorAt(i) : null;
            bytes.add(color !== null ? ImagePersistencePcx.toByte(color.r()) : 0);
            bytes.add(color !== null ? ImagePersistencePcx.toByte(color.g()) : 0);
            bytes.add(color !== null ? ImagePersistencePcx.toByte(color.b()) : 0);
        }
        try {
            out.writeBytes(Uint8Array.from(bytes), 0, bytes.size());
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException("ImagePersistencePcx: can not write the image", e);
            }
            throw e;
        }
    }
}
