// Translation of cpp/base/src/test/vsdk/toolkit/io/image/ImagePersistencePcxTest.cpp
import { describe, it } from "vitest";
import { expectEq } from "../../GTestAssertions.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { ImagePersistencePcx } from "vsdk/toolkit/io/image/ImagePersistencePcx.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";

/**
The tests of ImagePersistencePcx.
*/
describe("ImagePersistencePcxTest", () => {
    it("WritesTheHeaderTheIndexesAndThePalette", () => {
        // Arrange: a 3 x 2 image whose index 0xC5 needs a run of 1, and a palette whose color i is (i, 255 - i, 7)
        const indexes = new ArrayList<number>();
        const values = [1, 0xc5, 3, 0xbf, 0, 0xff];
        for (let i = 0; i < 6; i++) {
            indexes.add(values[i]!);
        }
        const palette = new RGBColorPalette();
        palette.init(ImagePersistencePcx.COLORS);
        for (let i = 0; i < ImagePersistencePcx.COLORS; i++) {
            palette.setColorAt(i, i / 255.0, (255 - i) / 255.0, 7 / 255.0);
        }
        const written = new ArrayList<number>();

        // Action
        {
            const bytes = new ByteArrayOutputStream();
            const out = new FilePersistenceElement(bytes);
            ImagePersistencePcx.exportIndexedImage(out, indexes, 3, 2, palette);
            const array = bytes.toByteArray();
            for (let i = 0; i < bytes.size(); i++) {
                written.add(array[i]!);
            }
        }

        // Assert
        const pixels = ImagePersistencePcx.HEADER_SIZE;
        expectEq(pixels + 8 + 1 + 3 * ImagePersistencePcx.COLORS, written.size());
        expectEq(0x0a, written.get(0));
        expectEq(5, written.get(1));
        expectEq(2, written.get(8));
        expectEq(1, written.get(10));
        expectEq(1, written.get(65));
        expectEq(3, written.get(66));
        expectEq(2, written.get(68));
        const expected = [1, 0xc1, 0xc5, 3, 0xbf, 0, 0xc1, 0xff];
        for (let i = 0; i < 8; i++) {
            expectEq(expected[i], written.get(pixels + i), String(i));
        }
        expectEq(ImagePersistencePcx.PALETTE_MARKER, written.get(pixels + 8));
        expectEq(200, written.get(pixels + 9 + 3 * 200));
        expectEq(55, written.get(pixels + 9 + 3 * 200 + 1));
        expectEq(7, written.get(pixels + 9 + 3 * 200 + 2));
    });
});
