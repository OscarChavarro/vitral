// Port of the tests of the BLOCKMAP of java/base/src/test/vsdk/toolkit/io/geometry/doom/DoomMapPersistenceTest.java
import { describe, expect, it } from "vitest";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomMapPersistence } from "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.js";

function wordBytes(words: number[], extraBytes: number): Uint8Array {
    const data = new Uint8Array(words.length * 2 + extraBytes);
    for (let i = 0; i < words.length; i++) {
        data[2 * i] = words[i]! & 0xff;
        data[2 * i + 1] = (words[i]! >> 8) & 0xff;
    }
    return data;
}

describe("DoomMapPersistenceTest", () => {
    it("given_blockMapLump_when_imported_then_itsHeaderOffsetsAndListsAreItsWords", () => {
        // Arrange: 2 x 1 blocks, two lists, the last one without its end, and an odd byte
        const words = [-776, -4872, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1];
        const data = wordBytes(words, 1);
        const input = FilePersistenceElement.ofBytes(data);

        // Action
        const grid = DoomMapPersistence.importBlockMap(input, data.length);

        // Assert
        expect(grid.getWords().toArray()).toEqual(words);
        expect(grid.getOrigin().equals(new Vector2Di(-776, -4872))).toBe(true);
        expect(grid.getListStarts().size()).toBe(2);
    });

    it("given_lumpShorterThanAHeader_when_imported_then_itsWordsAreKept", () => {
        // Arrange
        const data = wordBytes([5, -1, 7], 0);

        // Action
        const grid = DoomMapPersistence.importBlockMap(FilePersistenceElement.ofBytes(data), data.length);

        // Assert
        expect(grid.hasHeader()).toBe(false);
        expect(grid.getWords().toArray()).toEqual([5, -1, 7]);
    });
});
