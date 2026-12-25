// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomSectorReachPairTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSectorReachPair } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { twoRooms } from "./DoomMapTestRooms.js";

// The cells of the REJECT matrix of the two rooms of DoomMapTest: the sector 0 is the left room (from x = 0 to 64,
// floor 0, ceiling 128) and the sector 1 the right room (from x = 64 to 128, floor -16, ceiling 96).

/** The two rooms with another REJECT lump */
function twoRoomsWithReject(bytes: ArrayList<number>): DoomMap {
    const rooms = twoRooms();
    return new DoomMap(
        rooms.getName(),
        rooms.getSkyBackground(),
        rooms.getVertices(),
        rooms.getSectors(),
        rooms.getLineSides(),
        rooms.getLines(),
        rooms.getLineSegments(),
        rooms.getLeaves(),
        rooms.getNodes(),
        rooms.getLineBlockGrid(),
        new DoomSectorReachRejectionTable(2, bytes),
    );
}

describe("DoomSectorReachPairTest", () => {
    it("given_twoRooms_when_pairMade_then_itsCentersAreThoseOfTheAreasOfTheRooms", () => {
        // Arrange
        const map = twoRooms();

        // Action
        const pair = new DoomSectorReachPair(map, 0, 1);

        // Assert
        expect(pair.getFrom()).toBe(0);
        expect(pair.getTo()).toBe(1);
        expect(pair.getFromCenter().x()).toBeCloseTo(32.0, 9);
        expect(pair.getFromCenter().y()).toBeCloseTo(64.0, 9);
        expect(pair.getToCenter().x()).toBeCloseTo(96.0, 9);
        expect(pair.getToCenter().y()).toBeCloseTo(64.0, 9);
    });

    it("given_twoRooms_when_sightLineMade_then_itGoesFromTheMiddleOfOneRoomToTheOther", () => {
        // Arrange
        const pair = new DoomSectorReachPair(twoRooms(), 0, 1);

        // Action
        const line = pair.getSightLine();

        // Assert: each end has the number of its sector and the middle height of its room
        expect(line.getHeightCount()).toBe(1);
        expect(line.getStart().getIndex()).toBe(0);
        expect(line.getStart().getPosition().x()).toBe(32);
        expect(line.getStart().getHeight(0)).toBe(64);
        expect(line.getEnd().getIndex()).toBe(1);
        expect(line.getEnd().getPosition().x()).toBe(96);
        expect(line.getEnd().getHeight(0)).toBe(40);
    });

    it("given_oneBitSet_when_pairsMade_then_onlyThatDirectionIsRejected", () => {
        // Arrange: the bit 1 is the pair (0, 1), the bit 2 the pair (1, 0)
        const bytes = new ArrayList<number>();
        bytes.add(0x02);
        const map = twoRoomsWithReject(bytes);

        // Action
        const there = new DoomSectorReachPair(map, 0, 1);
        const back = new DoomSectorReachPair(map, 1, 0);

        // Assert
        expect(there.isCovered()).toBe(true);
        expect(there.isRejected()).toBe(true);
        expect(back.isCovered()).toBe(true);
        expect(back.isRejected()).toBe(false);
    });

    it("given_emptyLump_when_pairMade_then_itHasNoBit", () => {
        // Arrange
        const map = twoRoomsWithReject(new ArrayList<number>());

        // Action
        const pair = new DoomSectorReachPair(map, 1, 0);

        // Assert
        expect(pair.isCovered()).toBe(false);
        expect(pair.isRejected()).toBe(false);
    });

    it("given_twoRooms_when_pairsChecked_then_onlyTwoDifferentSectorsOfTheMapAreValid", () => {
        // Arrange
        const map = twoRooms();

        // Action and assert
        expect(DoomSectorReachPair.isValid(map, 0, 1)).toBe(true);
        expect(DoomSectorReachPair.isValid(map, 1, 0)).toBe(true);
        expect(DoomSectorReachPair.isValid(map, 1, 1)).toBe(false);
        expect(DoomSectorReachPair.isValid(map, 0, 2)).toBe(false);
        expect(DoomSectorReachPair.isValid(map, -1, 0)).toBe(false);
    });
});
