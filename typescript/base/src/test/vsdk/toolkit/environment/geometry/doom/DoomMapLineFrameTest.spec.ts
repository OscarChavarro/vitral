// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapLineFrameTest.java
import { describe, expect, it } from "vitest";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomMapLineFrame } from "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.js";
import { twoRooms } from "./DoomMapTestRooms.js";

// The frame of the line between the two rooms of DoomMapTest: the left one goes from 0 to 128 and the right one from -16
// to 96.
describe("DoomMapLineFrameTest", () => {
    it("given_lineBetweenTwoSectors_when_framesMade_then_heightsOfBothInOrder", () => {
        // Action
        const frames = DoomMapLineFrame.framesOf(twoRooms());

        // Assert
        const frame = frames.get(0);
        expect(frames.size()).toBe(1);
        expect(frame.getIndex()).toBe(0);
        expect(frame.getStart().getIndex()).toBe(1);
        expect(frame.getStart().getPosition()).toEqual(new Vector2Di(64, 0));
        expect(frame.getEnd().getIndex()).toBe(4);
        expect(frame.getEnd().getPosition()).toEqual(new Vector2Di(64, 128));
        expect(frame.getHeightCount()).toBe(4);
        expect(frame.getHeight(0)).toBe(-16);
        expect(frame.getHeight(1)).toBe(0);
        expect(frame.getHeight(2)).toBe(96);
        expect(frame.getHeight(3)).toBe(128);
    });

    it("given_lineWithoutSides_when_framesMade_then_atTheHeightZero", () => {
        // Arrange
        const map = twoRooms();
        map.getLines().add(
            new DoomLine(0, 5, 0, 0, 0, DoomLineSideIndex.NO_SIDE.getIndex(), DoomLineSideIndex.NO_SIDE.getIndex()),
        );

        // Action
        const frame = DoomMapLineFrame.framesOf(map).get(1);

        // Assert
        expect(frame.getHeightCount()).toBe(1);
        expect(frame.getHeight(0)).toBe(0);
    });
});
