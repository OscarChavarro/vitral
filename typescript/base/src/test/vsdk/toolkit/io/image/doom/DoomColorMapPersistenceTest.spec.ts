// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomColorMapPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe } from "../../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomColorMapPersistence } from "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.js";
import type { DoomColorMaps } from "vsdk/toolkit/media/doom/DoomColorMaps.js";

/**
The tests of DoomColorMapPersistence, with their helpers.
*/
describe("DoomColorMapPersistenceTest", () => {
    /**
    A lump of size bytes: the byte i is the map (i / 256) plus the color (i % 256), modulo 256
    */
    const lumpOf = (size: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < size; i++) {
            bytes.add((Math.trunc(i / 256) + (i % 256)) & 0xff);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): DoomColorMaps | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        let maps: DoomColorMaps | null = null;
        try {
            maps = DoomColorMapPersistence.importColorMaps(input, bytes.size());
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            maps = null;
        }
        return maps;
    };

    it("ReadsTheWholeMaps", () => {
        // Arrange: 34 maps, as Doom has, and part of another one
        const bytes = lumpOf(34 * 256 + 100);

        // Action
        const maps = read(bytes);

        // Assert
        expectNe(null, maps);
        expectEq(34, maps!.getCount());
        expectEq(7, maps!.getIndex(0, 7));
        expectEq(40, maps!.getIndex(33, 7));
    });

    it("ALumpWithoutAWholeMapIsNotRead", () => {
        // Arrange
        const bytes = lumpOf(255);

        // Action
        const maps = read(bytes);

        // Assert
        expectEq(null, maps);
    });
});
