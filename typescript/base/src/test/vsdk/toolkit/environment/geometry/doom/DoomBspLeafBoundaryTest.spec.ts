// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundaryTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import type { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { DoomBspLeafBoundary } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.js";
import { DoomBspLeafPolygons } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.js";
import { DoomBspTree } from "vsdk/toolkit/environment/geometry/doom/DoomBspTree.js";
import type { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { splitRoom } from "./DoomBspLeafTestFixtures.js";

// The boundaries of the two leaves of splitRoom.

function boundaryOf(map: DoomMap, leaf: number): DoomBspLeafBoundary {
    return new DoomBspLeafBoundary(
        map,
        new DoomBspTree(map.getNodes()),
        new DoomBspLeafPolygons(map).getPolygon(leaf),
        leaf,
    );
}

describe("DoomBspLeafBoundaryTest", () => {
    it("given_leafSplitByAPartition_when_bounded_then_threeWallsAndTheOpeningOfTheNode", () => {
        // Arrange
        const map = splitRoom();

        // Action
        const boundary = boundaryOf(map, 0);

        // Assert
        expect(boundary.getLeaf()).toBe(0);
        expect(boundary.getEdgeCount()).toBe(4);
        let walls = 0;
        let segs = 0;
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            if (boundary.isWall(i)) {
                walls++;
                segs |= 1 << boundary.getEdgeLineSegment(i);
                expect(boundary.getEdgePartitionNode(i)).toBe(DoomBspTree.NO_NODE);
            } else {
                expect(boundary.getEdgeLineSegment(i)).toBe(DoomBspLeafBoundary.NO_LINE_SEGMENT);
                expect(boundary.getEdgePartitionNode(i)).toBe(0);
                expect(boundary.getEdgeStart(i).x()).toBeCloseTo(64.0, 6);
                expect(boundary.getEdgeEnd(i).x()).toBeCloseTo(64.0, 6);
            }
        }
        expect(walls).toBe(3);
        expect(segs).toBe(0b111);
    });

    it("given_leaf_when_bounded_then_centerIsInsideAndEdgesAreClosed", () => {
        // Arrange
        const map = splitRoom();

        // Action
        const boundary = boundaryOf(map, 1);
        const center = boundary.getCenter();

        // Assert
        expect(center.x()).toBeCloseTo(32.0, 6);
        expect(center.y()).toBeCloseTo(64.0, 6);
        for (let i = 0; i < boundary.getEdgeCount(); i++) {
            const end = boundary.getEdgeEnd(i);
            const next = boundary.getEdgeStart((i + 1) % boundary.getEdgeCount());
            expect(end.x()).toBeCloseTo(next.x(), 6);
            expect(end.y()).toBeCloseTo(next.y(), 6);
        }
    });

    it("given_leafWithoutArea_when_bounded_then_noEdges", () => {
        // Arrange
        const map = splitRoom();

        // Action
        const boundary = new DoomBspLeafBoundary(map, new DoomBspTree(map.getNodes()), new ArrayList<Vector2Dd>(), 0);

        // Assert
        expect(boundary.getEdgeCount()).toBe(0);
        expect(boundary.getCenter().x()).toBeCloseTo(0.0, 6);
    });
});
