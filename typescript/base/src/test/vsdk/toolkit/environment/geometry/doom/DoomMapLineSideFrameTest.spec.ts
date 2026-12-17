// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrameTest.java
import { describe, expect, it } from "vitest";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineSideIndex } from "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.js";
import { DoomMapLineSideFrame } from "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.js";
import { splitLines } from "./DoomBspLeafTestFixtures.js";
import { twoRooms } from "./DoomMapTestRooms.js";

// The two edges of the line between the two rooms of DoomMapTest: it goes up from the vertex 1 to the vertex 4, with the
// right room (sector 1) in front and the left one (sector 0) behind.
describe("DoomMapLineSideFrameTest", () => {
    it("given_lineBetweenTwoSectors_when_framesMade_then_twoOppositeEdgesWithTheHeightsOfTheirSectors", () => {
        // Action
        const frames = DoomMapLineSideFrame.framesOf(twoRooms());

        // Assert
        const front = frames.get(0);
        const back = frames.get(1);
        expect(frames.size()).toBe(2);
        expect(front.getLineSide()).toBe(0);
        expect(front.getSector()).toBe(1);
        expect(front.getFrame().getIndex()).toBe(0);
        expect(front.getFrame().getStart().getIndex()).toBe(1);
        expect(front.getFrame().getEnd().getIndex()).toBe(4);
        expect(front.getFrame().getHeightCount()).toBe(2);
        expect(front.getFrame().getHeight(0)).toBe(-16);
        expect(front.getFrame().getHeight(1)).toBe(96);
        expect(back.getLineSide()).toBe(1);
        expect(back.getSector()).toBe(0);
        expect(back.getFrame().getIndex()).toBe(0);
        expect(back.getFrame().getStart().getIndex()).toBe(4);
        expect(back.getFrame().getEnd().getIndex()).toBe(1);
        expect(back.getFrame().getHeight(0)).toBe(0);
        expect(back.getFrame().getHeight(1)).toBe(128);
    });

    it("given_lineSegments_when_framesMade_then_edgesBetweenTheirVerticesWithTheSideAndTheSectorOfTheirLine", () => {
        // Arrange
        const split = splitLines();

        // Action
        const frames = DoomMapLineSideFrame.framesOfLineSegments(split);
        const back = DoomMapLineSideFrame.ofLineSegment(twoRooms(), 1);

        // Assert: the seg 0 is the right half of the line 0; the seg 1 of the two rooms runs along the back side
        expect(frames.size()).toBe(6);
        expect(frames.get(0).getLineSide()).toBe(0);
        expect(frames.get(0).getSector()).toBe(0);
        expect(frames.get(0).getFrame().getIndex()).toBe(0);
        expect(frames.get(0).getFrame().getStart().getIndex()).toBe(4);
        expect(frames.get(0).getFrame().getEnd().getIndex()).toBe(3);
        expect(frames.get(0).getFrame().getHeight(0)).toBe(0);
        expect(frames.get(0).getFrame().getHeight(1)).toBe(128);
        expect(frames.get(3).getFrame().getIndex()).toBe(2);
        expect(back.getLineSide()).toBe(1);
        expect(back.getSector()).toBe(0);
        expect(back.getFrame().getStart().getIndex()).toBe(4);
        expect(back.getFrame().getEnd().getIndex()).toBe(1);
    });

    it("given_sideSharedByTwoLinesAndLineWithoutSides_when_framesMade_then_anEdgeInEachLineThatHasIt", () => {
        // Arrange
        const none = DoomLineSideIndex.NO_SIDE.getIndex();
        const map = twoRooms();
        map.getLines().add(new DoomLine(0, 5, 0, 0, 0, none, none));
        map.getLines().add(new DoomLine(5, 4, 0, 0, 0, 1, none));

        // Action
        const frames = DoomMapLineSideFrame.framesOf(map);

        // Assert
        expect(frames.size()).toBe(3);
        expect(frames.get(2).getLineSide()).toBe(1);
        expect(frames.get(2).getFrame().getIndex()).toBe(2);
        expect(frames.get(2).getFrame().getStart().getIndex()).toBe(5);
    });
});
