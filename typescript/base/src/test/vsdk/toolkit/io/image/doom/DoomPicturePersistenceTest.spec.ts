// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomPicturePersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse } from "../../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomPicturePersistence } from "vsdk/toolkit/io/image/doom/DoomPicturePersistence.js";
import type { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";

/**
The tests of DoomPicturePersistence, with their helpers.
*/
describe("DoomPicturePersistenceTest", () => {
    /**
    The picture of the bytes
    */
    const importPicture = (bytes: ArrayList<number>): DoomPicture => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        return DoomPicturePersistence.importPicture(input, bytes.size());
    };

    const addShort = (bytes: ArrayList<number>, value: number): void => {
        bytes.add(value & 0xff);
        bytes.add((value >> 8) & 0xff);
    };

    const addInt = (bytes: ArrayList<number>, value: number): void => {
        addShort(bytes, value & 0xffff);
        addShort(bytes, (value >> 16) & 0xffff);
    };

    const addBytes = (bytes: ArrayList<number>, values: number[], count: number): void => {
        for (let i = 0; i < count; i++) {
            bytes.add(values[i]! & 0xff);
        }
    };

    /**
    The message of the IOException that the action throws, or the empty text
    */
    const messageOf = (action: () => void): string => {
        let message = "";
        try {
            action();
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            message = e.getMessage() ?? "";
        }
        return message;
    };

    it("ReadsAPictureByColumnsOfPosts", () => {
        // Arrange: 3 x 4 texels, offsets (1, 2); the column 0 has a post of 2
        // texels at the row 1, the column 1 none, the column 2 a texel at the
        // rows 0 and 3
        const bytes = new ArrayList<number>();
        addShort(bytes, 3);
        addShort(bytes, 4);
        addShort(bytes, 1);
        addShort(bytes, 2);
        addInt(bytes, 20);
        addInt(bytes, 27);
        addInt(bytes, 28);
        const columns = [1, 2, 0, 5, 6, 0, 255, 255, 0, 1, 0, 7, 0, 3, 1, 0, 8, 0, 255];
        addBytes(bytes, columns, 19);

        // Action
        const picture = importPicture(bytes);

        // Assert
        expectEq(3, picture.getWidth());
        expectEq(4, picture.getHeight());
        expectEq(1, picture.getLeftOffset());
        expectEq(2, picture.getTopOffset());
        expectFalse(picture.isOpaque(0, 0));
        expectEq(5, picture.getIndex(0, 1));
        expectEq(6, picture.getIndex(0, 2));
        expectFalse(picture.isOpaque(0, 3));
        for (let y = 0; y < 4; y++) {
            expectFalse(picture.isOpaque(1, y));
        }
        expectEq(7, picture.getIndex(2, 0));
        expectFalse(picture.isOpaque(2, 1));
        expectEq(8, picture.getIndex(2, 3));
    });

    it("APictureWithoutWidthIsNotRead", () => {
        // Arrange
        const bytes = new ArrayList<number>();
        for (let i = 0; i < 4; i++) {
            addShort(bytes, 0);
        }

        // Action
        const message = messageOf(() => importPicture(bytes));

        // Assert
        expectEq("DoomPicturePersistence: the size of the picture is not valid", message);
    });

    it("APostPastTheEndOfTheLumpIsNotRead", () => {
        // Arrange: a column whose post is longer than the lump
        const bytes = new ArrayList<number>();
        addShort(bytes, 1);
        addShort(bytes, 8);
        addShort(bytes, 0);
        addShort(bytes, 0);
        addInt(bytes, 12);
        const column = [0, 8, 0, 1, 2];
        addBytes(bytes, column, 5);

        // Action
        const message = messageOf(() => importPicture(bytes));

        // Assert
        expectEq("DoomPicturePersistence: read past the end of the lump", message);
    });

    it("ReadsAFlatByRowsOf64Texels", () => {
        // Arrange
        const bytes = new ArrayList<number>();
        for (let i = 0; i < 64 * 64; i++) {
            bytes.add(Math.trunc(i / 64) & 0xff);
        }
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));

        // Action
        const flat = DoomPicturePersistence.importFlat(input, bytes.size());

        // Assert
        expectEq(64, flat.getWidth());
        expectEq(64, flat.getHeight());
        expectEq(0, flat.getIndex(63, 0));
        expectEq(17, flat.getIndex(5, 17));
        expectFalse(flat.hasTransparency());
    });
});
