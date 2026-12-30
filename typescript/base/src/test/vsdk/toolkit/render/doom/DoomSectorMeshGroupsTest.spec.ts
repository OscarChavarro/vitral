// Translation of cpp/base/src/test/vsdk/toolkit/render/doom/DoomSectorMeshGroupsTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspLeaf } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeaf.js";
import { DoomBspLineSegment } from "vsdk/toolkit/environment/geometry/doom/DoomBspLineSegment.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomLine } from "vsdk/toolkit/environment/geometry/doom/DoomLine.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";
import { DoomLineSide } from "vsdk/toolkit/environment/geometry/doom/DoomLineSide.js";
import { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomMapDynamicState } from "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.js";
import { DoomSector } from "vsdk/toolkit/environment/geometry/doom/DoomSector.js";
import { DoomSectorReachRejectionTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.js";
import { DoomSkyBackground } from "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.js";
import { FixedPointDefs } from "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { DoomSectorMeshGroups } from "vsdk/toolkit/render/doom/DoomSectorMeshGroups.js";

/**
The tests of DoomSectorMeshGroups, with their helpers.
*/
describe("DoomSectorMeshGroupsTest", () => {
    const FRACUNIT = FixedPointDefs.FRACUNIT;

    /**
    A map of four sectors and nothing else: the groups only look at the sectors
    */
    const fourSectors = (): DoomMap => {
        const sectors = new ArrayList<DoomSector>();
        for (let i = 0; i < 4; i++) {
            sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        }
        return new DoomMap(
            "SECTORS",
            new DoomSkyBackground("F_SKY1", "SKY1"),
            new ArrayList<Vector2Di>(),
            sectors,
            new ArrayList<DoomLineSide>(),
            new ArrayList<DoomLine>(),
            new ArrayList<DoomBspLineSegment>(),
            new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(),
            new DoomLineBlockGrid(new ArrayList<number>()),
            new DoomSectorReachRejectionTable(4, new ArrayList<number>()),
        );
    };

    const movable = (a: boolean, b: boolean, c: boolean, d: boolean): ArrayList<boolean> => {
        const flags = new ArrayList<boolean>();
        flags.add(a);
        flags.add(b);
        flags.add(c);
        flags.add(d);
        return flags;
    };

    it("EachSectorThatMayMoveHasAGroupOfItsOwn", () => {
        // Arrange
        const map = fourSectors();
        const state = new DoomMapDynamicState(map);

        // Action
        const groups = new DoomSectorMeshGroups(state, movable(false, true, false, true));

        // Assert: the static group, and the groups of the sectors 1 and 3
        expectEq(3, groups.getGroupCount());
        expectEq(0, groups.getGroupOf(0));
        expectEq(1, groups.getGroupOf(1));
        expectEq(0, groups.getGroupOf(2));
        expectEq(2, groups.getGroupOf(3));
    });

    it("AnUpdateGivesTheSectorsThatChangedOnce", () => {
        // Arrange
        const map = fourSectors();
        const state = new DoomMapDynamicState(map);
        const groups = new DoomSectorMeshGroups(state, movable(false, true, false, true));
        const unchanged = new ArrayList<number>();
        const changed = new ArrayList<number>();
        const again = new ArrayList<number>();

        // Action
        const before = groups.update(state, unchanged);
        state.setCeilingZ(3, 64 * FRACUNIT);
        const moved = groups.update(state, changed);
        const twice = groups.update(state, again);

        // Assert
        expectFalse(before);
        expectEq(0, unchanged.size());
        expectFalse(moved);
        expectEq(1, changed.size());
        expectEq(3, changed.get(0));
        expectFalse(twice);
        expectEq(0, again.size());
        expectEq(3, groups.getGroupCount());
    });

    it("ASectorThatChangesWithoutAGroupGetsOne", () => {
        // Arrange
        const map = fourSectors();
        const state = new DoomMapDynamicState(map);
        const groups = new DoomSectorMeshGroups(state, movable(false, true, false, false));
        const changed = new ArrayList<number>();

        // Action
        state.setFloorZ(2, 8 * FRACUNIT);
        const regrouped = groups.update(state, changed);

        // Assert
        expectTrue(regrouped);
        expectEq(1, changed.size());
        expectEq(2, changed.get(0));
        expectEq(3, groups.getGroupCount());
        expectEq(2, groups.getGroupOf(2));
        expectEq(0, groups.getGroupOf(0));
    });
});
