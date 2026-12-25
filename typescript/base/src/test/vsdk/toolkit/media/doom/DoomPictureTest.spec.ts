// Translation of cpp/base/src/test/vsdk/toolkit/media/doom/DoomPictureTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { RGBAPixel } from "vsdk/toolkit/media/image/RGBAPixel.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";

/**
The tests of DoomPicture, with their helpers. The C++ casts to `unsigned char` are `& 0xff`.
*/
describe("DoomPictureTest", () => {
    const bytesOf = (values: number[], count: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < count; i++) {
            bytes.add(values[i]! & 0xff);
        }
        return bytes;
    };

    it("IsEmptyWithoutTexels", () => {
        // Arrange
        const empty = new DoomPicture();

        // Action and assert
        expectTrue(empty.isEmpty());
        expectFalse(empty.hasTransparency());
        expectEq(0, empty.getWidth());
    });

    it("ExportsTheColorsOfItsTexelsAndBlackForTheTransparentOnes", () => {
        // Arrange: two texels of the color 1 and a transparent one, with a palette whose color 1 is (255, 128, 0)
        const indexes = [1, 7, 1];
        const opaque = [1, 0, 1];
        const picture = new DoomPicture(3, 1, 0, 0, bytesOf(indexes, 3), bytesOf(opaque, 3));
        const palette = new RGBColorPalette();
        palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
        palette.setColorAt(7, 1.0, 1.0, 1.0);

        // Action
        const image = picture.exportToRgbImage(palette);

        // Assert
        const texel = new RGBPixel();
        image.getPixelRgb(0, 0, texel);
        expectEq(255, texel.getR() & 0xff);
        expectEq(128, texel.getG() & 0xff);
        expectEq(0, texel.getB() & 0xff);
        image.getPixelRgb(1, 0, texel);
        expectEq(0, texel.getR() & 0xff);
        expectEq(0, texel.getG() & 0xff);
        expectTrue(picture.hasTransparency());
    });

    it("ExportsItsTransparentTexelsWithoutAlpha", () => {
        // Arrange: a texel of the color 1 and a transparent one
        const indexes = [1, 7];
        const opaque = [1, 0];
        const picture = new DoomPicture(2, 1, 0, 0, bytesOf(indexes, 2), bytesOf(opaque, 2));
        const palette = new RGBColorPalette();
        palette.setColorAt(1, 1.0, 128 / 255.0, 0.0);
        palette.setColorAt(7, 1.0, 1.0, 1.0);

        // Action
        const image = picture.exportToRgbaImage(palette);

        // Assert
        const texel = new RGBAPixel();
        image.getPixelRgba(0, 0, texel);
        expectEq(255, texel.getR() & 0xff);
        expectEq(128, texel.getG() & 0xff);
        expectEq(255, texel.getA() & 0xff);
        image.getPixelRgba(1, 0, texel);
        expectEq(0, texel.getA() & 0xff);
    });
});
