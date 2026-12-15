// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomLineTest.java
import { describe, expect, it } from "vitest";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineFlag } from "vsdk/toolkit/environment/geometry/doom/DoomLineFlag.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";

describe("DoomLineTest", () => {
    it("given_flags_when_asked_then_theBitsOfTheRecord", () => {
        // Arrange: a secret door of two sides
        const line = new DoomLine(3, 4, 0x24, 1, 0, 0, 1);

        // Action / Assert
        expect(line.hasFlag(DoomLineFlag.TWO_SIDED)).toBe(true);
        expect(line.hasFlag(DoomLineFlag.SECRET)).toBe(true);
        expect(line.hasFlag(DoomLineFlag.BLOCKS)).toBe(false);
        expect(line.getFlags()).toBe(DoomLineFlag.TWO_SIDED.getMask() | DoomLineFlag.SECRET.getMask());
    });

    it("given_flag_when_asked_then_itsBit", () => {
        // Action / Assert
        expect(DoomLineFlag.BLOCKS.getMask()).toBe(1);
        expect(DoomLineFlag.BLOCKS_MONSTERS.getMask()).toBe(2);
        expect(DoomLineFlag.TWO_SIDED.getMask()).toBe(4);
        expect(DoomLineFlag.UPPER_TEXTURE_UNPEGGED.getMask()).toBe(8);
        expect(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask()).toBe(16);
        expect(DoomLineFlag.SECRET.getMask()).toBe(32);
    });

    it("given_lineOfOneSide_when_asked_then_onlyTheFrontOne", () => {
        // Arrange
        const line = new DoomLine(0, 1, 1, 0, 0, 7, DoomLineSideIndex.NO_SIDE.getIndex());

        // Action / Assert
        expect(line.hasFrontSide()).toBe(true);
        expect(line.hasSide(0)).toBe(true);
        expect(line.hasBackSide()).toBe(false);
        expect(line.hasSide(1)).toBe(false);
        expect(line.getBackSide()).toBe(-1);
        expect(new DoomLine().hasFrontSide()).toBe(false);
    });
});
