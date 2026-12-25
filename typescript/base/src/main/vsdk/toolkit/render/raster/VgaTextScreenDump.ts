import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { VgaFont } from "../../media/font/VgaFont.js";

/**
Port of `vsdk.toolkit.render.raster.VgaTextScreenDump`.

A dump of the memory of the text mode of the VGA in its mode of 80 x 25
characters (at 0xB800:0000 on the PC): two bytes for each cell, row by row,
the character, in the code page of the screen, and its attribute, with the
color of the character in the low 4 bits, the color of the background in the
next 3 and the blink in the high one. Screens such as the ENDOOM lump of the
Doom engine are such dumps.

Its image is the one the VGA shows with a font of 8 pixels wide: each cell
is the glyph of its character, with its pixels in the color of the character
and the others in the color of the background, from the 16 colors of the
text mode. The image is meant to be shown scaled by a whole factor
(getScale) and with the nearest pixel, so that each of its pixels is a
square of the same size.
*/
export class VgaTextScreenDump {
    public static readonly COLUMNS = 80;
    public static readonly ROWS = 25;
    public static readonly SIZE = 2 * VgaTextScreenDump.COLUMNS * VgaTextScreenDump.ROWS;

    // The 16 colors of the text mode of the VGA (those of the CGA), 0xRRGGBB
    private static readonly COLORS: readonly number[] = [
        0x000000, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa, 0x555555, 0x5555ff, 0x55ff55,
        0x55ffff, 0xff5555, 0xff55ff, 0xffff55, 0xffffff,
    ];

    private readonly bytes: Uint8Array;

    /**
    bytes has the SIZE bytes of the dump
    */
    public constructor(inBytes: Uint8Array) {
        if (inBytes.length !== VgaTextScreenDump.SIZE) {
            throw new IllegalArgumentException(
                "VgaTextScreenDump: " + inBytes.length + " bytes are not a screen of " + VgaTextScreenDump.SIZE,
            );
        }
        this.bytes = inBytes.slice();
    }

    /**
    The color index (0 to 15) of the palette of the text mode, as 0xRRGGBB
    */
    public static getColor(index: number): number {
        return VgaTextScreenDump.COLORS[index]!;
    }

    public getCharacter(column: number, row: number): number {
        return this.bytes[2 * (row * VgaTextScreenDump.COLUMNS + column)]!;
    }

    public getAttribute(column: number, row: number): number {
        return this.bytes[2 * (row * VgaTextScreenDump.COLUMNS + column) + 1]!;
    }

    /**
    The color of the character, from 0 to 15
    */
    public getForeground(column: number, row: number): number {
        return this.getAttribute(column, row) & 0x0f;
    }

    /**
    The color of the background, from 0 to 7
    */
    public getBackground(column: number, row: number): number {
        return (this.getAttribute(column, row) >> 4) & 0x07;
    }

    public isBlinking(column: number, row: number): boolean {
        return (this.getAttribute(column, row) & 0x80) !== 0;
    }

    /**
    The width of the image of the screen, in pixels
    */
    public static getImageWidth(_font: VgaFont): number {
        return VgaTextScreenDump.COLUMNS * VgaFont.GLYPH_WIDTH;
    }

    /**
    The height of the image of the screen, in pixels
    */
    public static getImageHeight(font: VgaFont): number {
        return VgaTextScreenDump.ROWS * font.getGlyphHeight();
    }

    /**
    The image of the screen, its first row the top one
    @param font the font of the characters
    @param blinkingShown false for the half of the blink in which the
    characters that blink are not shown, only their background
    @return a new image of getImageWidth(font) x getImageHeight(font) pixels
    */
    /// OWN (return): new object; the caller owns it
    public computeImage(font: VgaFont, blinkingShown: boolean): RGBImageUncompressed {
        const glyphHeight = font.getGlyphHeight();
        /// OWN: returned to the caller
        const image = new RGBImageUncompressed();
        image.init(VgaTextScreenDump.getImageWidth(font), VgaTextScreenDump.getImageHeight(font));
        for (let row = 0; row < VgaTextScreenDump.ROWS; row++) {
            for (let column = 0; column < VgaTextScreenDump.COLUMNS; column++) {
                const character = this.getCharacter(column, row);
                const foreground = VgaTextScreenDump.COLORS[this.getForeground(column, row)]!;
                const background = VgaTextScreenDump.COLORS[this.getBackground(column, row)]!;
                const shown = blinkingShown || !this.isBlinking(column, row);
                for (let y = 0; y < glyphHeight; y++) {
                    for (let x = 0; x < VgaFont.GLYPH_WIDTH; x++) {
                        const color = shown && font.isSet(character, x, y) ? foreground : background;
                        image.putPixel(
                            column * VgaFont.GLYPH_WIDTH + x,
                            row * glyphHeight + y,
                            (color >> 16) & 0xff,
                            (color >> 8) & 0xff,
                            color & 0xff,
                        );
                    }
                }
            }
        }
        return image;
    }

    /**
    The largest whole factor by which an image fits in a viewport, and 1 when
    not even the image fits
    */
    public static getScale(
        imageWidth: number,
        imageHeight: number,
        viewportWidth: number,
        viewportHeight: number,
    ): number {
        return Math.max(1, Math.min(Math.trunc(viewportWidth / imageWidth), Math.trunc(viewportHeight / imageHeight)));
    }

    /**
    The first pixel, along one axis of the viewport, of an image of imageSize
    pixels scaled by scale and centered in viewportSize pixels (negative when
    the image does not fit)
    */
    public static getOffset(imageSize: number, scale: number, viewportSize: number): number {
        return Math.floor((viewportSize - imageSize * scale) / 2);
    }
}
