// Port of java/base/src/test/vsdk/toolkit/render/BinaryTreePainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomBspTree } from "vsdk/toolkit/environment/geometry/doom/DoomBspTree.js";
import { BinaryTreeLayout } from "vsdk/toolkit/render/BinaryTreeLayout.js";
import { BinaryTreePainter } from "vsdk/toolkit/render/BinaryTreePainter.js";
import { DoomBspTreeSource } from "vsdk/toolkit/render/doom/DoomBspTreeSource.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";

// A root (node 0) with two leaves, seen at the scale 1 in a view of 200 x 100 pixels centered on the root.

function layout(): BinaryTreeLayout {
    const nodes = new ArrayList<DoomBspNode>();
    nodes.add(
        new DoomBspNode(
            new Vector2Di(0, 0),
            new Vector2Di(0, 64),
            new Bounds2Di(),
            new Bounds2Di(),
            5 | DoomBspNode.LEAF_FLAG,
            6 | DoomBspNode.LEAF_FLAG,
        ),
    );
    return new BinaryTreeLayout(new DoomBspTreeSource(new DoomBspTree(nodes)));
}

function paint(
    selections: (ColorRgb | null)[] | null,
    scale: number,
    leafSelections: (ColorRgb | null)[] | null = null,
): Gizmo2DDrawList.Primitive[] {
    const out = new Gizmo2DDrawList();
    BinaryTreePainter.paintTree(out, layout(), selections, leafSelections, 0.0, 0.0, scale, 200.0, 100.0);
    return out.getPrimitivesInDrawingOrder();
}

describe("BinaryTreePainterTest", () => {
    it("arcsThenBoxesWithTheirIndexes", () => {
        // Action
        const primitives = paint(null, 1.0);

        // Assert: two arcs, then a frame, a fill and a text for each of the three boxes
        expect(primitives).toHaveLength(2 + 3 * 3);
        expect(primitives[0]!.getKind()).toBe(Gizmo2DDrawList.Kind.LINE);
        expect(primitives[4]!.getX(0)).toBeCloseTo(100.0, 9);
        expect(primitives[4]!.getText()).toBe("0");
        expect(primitives[7]!.getText()).toBe("s6");
        expect(primitives[10]!.getText()).toBe("s5");
        // The arc to the left leaf starts under the root and ends over the leaf
        expect(primitives[0]!.getY(0)).toBeCloseTo(50.0 + BinaryTreeLayout.NODE_HEIGHT / 2.0, 9);
    });

    it("aSelectedNodeHasAThickFrameOfItsColor", () => {
        // Arrange
        const blue = new ColorRgb(0.0, 0.0, 1.0);

        // Action
        const primitives = paint([blue], 1.0);

        // Assert
        const frame = primitives[2]!;
        expect(frame.getColor().getB()).toBeCloseTo(1.0, 9);
        expect(frame.getX(0)).toBeCloseTo(
            100.0 - BinaryTreeLayout.NODE_WIDTH / 2.0 - BinaryTreePainter.SELECTION_WIDTH,
            9,
        );
    });

    it("aSelectedLeafHasAThickFrameOfItsColor", () => {
        // Arrange: the leaf 6, the left child, is the second box
        const red = new ColorRgb(1.0, 0.0, 0.0);
        const leafSelections = new Array<ColorRgb | null>(7).fill(null);
        leafSelections[6] = red;

        // Action
        const primitives = paint(null, 1.0, leafSelections);

        // Assert: the frame of the root is not selected, the one of the leaf 6 is red and wider
        expect(primitives[2]!.getColor().getR()).toBeLessThan(0.5);
        const frame = primitives[5]!;
        expect(frame.getColor().getR()).toBeCloseTo(1.0, 9);
        expect(frame.getX(1) - frame.getX(0)).toBeCloseTo(
            BinaryTreeLayout.LEAF_WIDTH + 2.0 * BinaryTreePainter.SELECTION_WIDTH,
            9,
        );
    });

    it("smallTextsAreLeftOutAndPixelsGoBackToTheDrawing", () => {
        // Action
        const primitives = paint(null, 0.25);
        const point = BinaryTreePainter.toDrawing(150.0, 50.0, 0.0, 0.0, 0.25, 200.0, 100.0);

        // Assert
        expect(primitives).toHaveLength(2 + 3 * 2);
        expect(point[0]).toBeCloseTo(200.0, 9);
        expect(point[1]).toBeCloseTo(0.0, 9);
    });
});
