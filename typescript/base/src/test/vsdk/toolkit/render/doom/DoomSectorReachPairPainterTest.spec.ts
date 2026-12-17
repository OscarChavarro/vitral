// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomSectorReachPairPainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomSectorReachPair } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomBspLeafPainter } from "vsdk/toolkit/render/doom/DoomBspLeafPainter.js";
import { DoomSectorReachPairPainter } from "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { twoRooms as roomsOfDoomMapTest } from "../../environment/geometry/doom/DoomMapTestRooms.js";

// The HUD of the cells of the REJECT matrix of two rooms side by side, split by the line x = 64: the sector 0 at the
// left, the sector 1 at the right.

function twoRooms(rejectBytes: ArrayList<number>): DoomMap {
    const rooms = roomsOfDoomMapTest();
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
        new DoomSectorReachRejectionTable(2, rejectBytes),
    );
}

function bytes(value: number): ArrayList<number> {
    const list = new ArrayList<number>();
    list.add(value);
    return list;
}

describe("DoomSectorReachPairPainterTest", () => {
    it("given_rejectedPair_when_hudRowsMade_then_theyNameBothSectorsAndTheSetBit", () => {
        // Arrange: the bit 1 is the pair (0, 1)
        const pair = new DoomSectorReachPair(twoRooms(bytes(0x02)), 0, 1);

        // Action
        const rows = DoomSectorReachPairPainter.getHudRows(pair);

        // Assert
        expect(rows.toArray()).toEqual(["Reject: sector 0 to sector 1", "bit 1: rejected, the sight is not checked"]);
    });

    it("given_checkedAndMissingPairs_when_hudRowsMade_then_theySayWhatTheBitIs", () => {
        // Arrange
        const checked = new DoomSectorReachPair(twoRooms(bytes(0x02)), 1, 0);
        const missing = new DoomSectorReachPair(twoRooms(new ArrayList<number>()), 1, 0);

        // Action
        const checkedRows = DoomSectorReachPairPainter.getHudRows(checked);
        const missingRows = DoomSectorReachPairPainter.getHudRows(missing);

        // Assert
        expect(checkedRows.toArray()).toEqual(["Reject: sector 1 to sector 0", "bit 0: the sight is checked"]);
        expect(missingRows.get(1)).toBe("no bit: the lump is shorter than the sectors need");
    });

    it("given_pair_when_hudPainted_then_itsRowsGoUnderTheNameOfTheMap", () => {
        // Arrange
        const pair = new DoomSectorReachPair(twoRooms(bytes(0x02)), 0, 1);
        const list = new Gizmo2DDrawList();

        // Action
        DoomSectorReachPairPainter.paintHud(list, pair);

        // Assert: two labels, at the rows of the table of a leaf
        const labels = list.getPrimitivesInDrawingOrder();
        expect(labels).toHaveLength(2);
        expect(labels[0]!.getText()).toBe("Reject: sector 0 to sector 1");
        expect(labels[0]!.getX(0)).toBe(DoomBspLeafPainter.HUD_MARGIN);
        expect(labels[1]!.getY(0)).toBe(DoomBspLeafPainter.HUD_TOP + 2.0 * DoomBspLeafPainter.HUD_ROW_HEIGHT);
    });
});
