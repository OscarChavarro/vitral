import { describe, expect, it } from "vitest";
import type { BinaryTreeNode } from "vsdk/toolkit/common/dataStructures/BinaryTreeNode.js";
import { Polygon2D } from "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.js";
import type { _Polygon2DContour } from "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.js";

// Polygon with a square contour around the origin for each half side
function buildSquares(...halfSides: number[]): Polygon2D {
    const polygon = new Polygon2D();
    halfSides.forEach((h, i) => {
        if (i > 0) {
            polygon.nextLoop();
        }
        polygon.addVertex(-h, -h);
        polygon.addVertex(h, -h);
        polygon.addVertex(h, h);
        polygon.addVertex(-h, h);
    });
    return polygon;
}

function collect(
    node: BinaryTreeNode<_Polygon2DContour | null> | null,
    contours: (_Polygon2DContour | null)[] = [],
): (_Polygon2DContour | null)[] {
    if (node !== null) {
        contours.push(node.getData());
        collect(node.getChild(), contours);
        collect(node.getSibling(), contours);
    }
    return contours;
}

describe("Polygon2DTest", () => {
    it.each([
        // Positions of the exterior, its hole, an island and the hole of the island
        [0, 1, 2, 3],
        [3, 2, 1, 0],
        [2, 0, 3, 1],
        [1, 3, 0, 2],
    ])("given nested contours in order %d %d %d %d when classified then the holes have their exterior", (...order) => {
        // 1. Arrange
        const halfSides = [0, 0, 0, 0];
        order.forEach((position, level) => {
            halfSides[position] = 4 - level;
        });
        const polygon = buildSquares(...halfSides);

        // Action
        polygon.classifyContourHoles();

        // Assert
        const [outer, hole, island, holeOfIsland] = order.map((position) => polygon.getLoops()[position]!);
        const inTree = collect(polygon.getHeadNode()!.getChild());
        expect(outer!.getExteriorContour()).toBeNull();
        expect(hole!.getExteriorContour()).toBe(outer);
        expect(island!.getExteriorContour()).toBeNull();
        expect(holeOfIsland!.getExteriorContour()).toBe(island);
        expect(inTree).toHaveLength(4);
        expect(new Set(inTree)).toEqual(new Set(polygon.getLoops()));
    });

    it("given a hole of an island when the contour around is erased then it is not a hole", () => {
        // 1. Arrange
        // Island, its hole, exterior, and the hole which contains the island
        const polygon = buildSquares(2, 1, 4, 3);
        polygon.classifyContourHoles();

        // Action
        polygon.eraseLastLoop();

        // Assert
        expect(polygon.getLoops()).toHaveLength(3);
        expect(polygon.getLoops()[0]!.getExteriorContour()).toBe(polygon.getLoops()[2]);
        expect(polygon.getLoops()[1]!.getExteriorContour()).toBeNull();
        expect(polygon.getLoops()[2]!.getExteriorContour()).toBeNull();
    });
});
