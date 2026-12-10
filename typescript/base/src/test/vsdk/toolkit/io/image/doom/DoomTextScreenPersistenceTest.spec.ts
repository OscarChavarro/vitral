// Translation of cpp/base/src/test/vsdk/toolkit/io/image/doom/DoomTextScreenPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { DoomTextScreenPersistence } from "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.js";
import { DoomTextScreen } from "vsdk/toolkit/media/doom/DoomTextScreen.js";

/**
The tests of DoomTextScreenPersistence, with their helpers. The C++
character literals are their codes.
*/
describe("DoomTextScreenPersistenceTest", () => {
    const SPACE = " ".charCodeAt(0);

    /**
    A lump of size bytes, all spaces with a white character on black, but the cell of the column x and the row y
    */
    const lumpOf = (size: number, x: number, y: number, character: number, attribute: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < size; i++) {
            bytes.add(i % 2 === 0 ? SPACE : 0x07);
        }
        const cell = 2 * (y * DoomTextScreen.WIDTH + x);
        if (cell + 1 < size) {
            bytes.set(cell, character & 0xff);
            bytes.set(cell + 1, attribute & 0xff);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): DoomTextScreen | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        let screen: DoomTextScreen | null = null;
        try {
            screen = DoomTextScreenPersistence.importTextScreen(input, bytes.size());
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            screen = null;
        }
        return screen;
    };

    it("ReadsTheCharacterAndTheColorsOfEachCell", () => {
        // Arrange: a blinking yellow 'D' on blue at the column 79 of the row 24
        const bytes = lumpOf(DoomTextScreenPersistence.SIZE, 79, 24, "D".charCodeAt(0), 0x9e);

        // Action
        const screen = read(bytes);

        // Assert
        expectNe(null, screen);
        expectEq("D".charCodeAt(0), screen!.getCharacter(79, 24));
        expectEq(0x0e, screen!.getForeground(79, 24));
        expectEq(1, screen!.getBackground(79, 24));
        expectTrue(screen!.isBlinking(79, 24));
        expectEq(SPACE, screen!.getCharacter(0, 0));
        expectFalse(screen!.isBlinking(0, 0));
    });

    it("ALumpShorterThanAScreenIsNotRead", () => {
        // Arrange
        const bytes = lumpOf(DoomTextScreenPersistence.SIZE - 1, 0, 0, SPACE, 0x07);

        // Action
        const screen = read(bytes);

        // Assert
        expectEq(null, screen);
    });
});
