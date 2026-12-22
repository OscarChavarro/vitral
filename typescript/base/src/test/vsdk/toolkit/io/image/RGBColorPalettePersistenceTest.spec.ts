import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { IOException } from "java/io/IOException.js";
import { Reader } from "java/io/Reader.js";
import { StringReader } from "java/io/StringReader.js";
import { RGBColorPalettePersistence } from "vsdk/toolkit/io/image/RGBColorPalettePersistence.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";

// Palettes read from GIMP texts and from raw bytes, with components from 0 to 1.

/** The colors as "r g b" lines, with the components scaled to bytes */
function described(palette: RGBColorPalette): string {
    let text = "";
    for (let i = 0; i < palette.size(); i++) {
        const color = palette.getColorAt(i)!;
        text +=
            Math.round(color.getR() * 255) +
            " " +
            Math.round(color.getG() * 255) +
            " " +
            Math.round(color.getB() * 255) +
            "\n";
    }
    return text;
}

/** A reader that fails after its text */
class FailingReader extends Reader {
    private readonly start = new StringReader("10 20 30\n40 50");

    public readChars(destination: string[], offset?: number, length?: number): number {
        const count = this.start.readChars(destination, offset, length);
        if (count < 0) {
            throw new IOException("broken");
        }
        return count;
    }

    public close(): void {}
}

/** A stream that tells whether it was closed */
class ClosingStream extends ByteArrayInputStream {
    public closed = false;

    public override close(): void {
        this.closed = true;
    }
}

describe("RGBColorPalettePersistenceTest", () => {
    it("given_gimpPalette_when_importing_then_readsTheLinesThatStartWithThreeNumbers", () => {
        // 1. Arrange
        const text =
            "GIMP Palette\n" +
            "Name: Test 2\n" +
            "Columns: 3\n" +
            "# 1 2 3\n" +
            "255 0 0\tRed\n" +
            "  0,128 , 255 Sky 2\n" +
            "51 102 153 204\n" +
            "12 34\n";

        // Action
        const palette = RGBColorPalettePersistence.importGimpPalette(new StringReader(text));

        // Assert
        expect(described(palette)).toBe("255 0 0\n0 128 255\n51 102 153\n");
        expect(palette.getColorAt(2)!.getR()).toBe(0.2);
    });

    it("given_readerThatFails_when_importingAGimpPalette_then_keepsTheColorsRead", () => {
        // Action
        const palette = RGBColorPalettePersistence.importGimpPalette(new FailingReader());

        // Assert
        expect(described(palette)).toBe("10 20 30\n");
    });

    it("given_rawBytes_when_importing_then_readsAColorByTrioAndClosesTheStream", () => {
        // 1. Arrange
        const source = new ClosingStream(Uint8Array.of(255, 0, 51, 0, 128, 255, 7, 8));

        // Action
        const palette = RGBColorPalettePersistence.importRawPalette(source);

        // Assert
        expect(described(palette)).toBe("255 0 51\n0 128 255\n");
        expect(palette.getColorAt(0)!.getR()).toBe(1.0);
        expect(source.closed).toBe(true);
    });
});
