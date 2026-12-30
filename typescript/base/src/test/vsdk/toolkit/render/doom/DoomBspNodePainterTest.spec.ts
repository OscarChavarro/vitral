// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomBspNodePainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomBspPartitionLine } from "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";
import { DoomBspNodePainter } from "vsdk/toolkit/render/doom/DoomBspNodePainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

// A node with its partition from (0, 0) in the direction (64, 0), its right box from (-50, -50) to (50, 0) and its
// left box from (-50, 0) to (50, 50), at the height 128, seen in a plan view of 400 x 200 pixels where a map unit is a
// pixel.

const RED = new ColorRgb(1.0, 0.0, 0.0);
const BLUE = new ColorRgb(0.0, 0.0, 1.0);

function node(): DoomBspNode {
    return new DoomBspNode(
        new Vector2Di(0, 0),
        new Vector2Di(64, 0),
        new Bounds2Di(new Vector2Di(-50, -50), new Vector2Di(50, 0)),
        new Bounds2Di(new Vector2Di(-50, 0), new Vector2Di(50, 50)),
        0,
        1,
    );
}

function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    const half = 100.0 * DoomViewerPlanView.FILL;
    DoomViewerPlanView.frame(camera, new Vector3Dd(-half, -half, 0), new Vector3Dd(half, half, 128));
    camera.updateVectors();
    return camera;
}

function expectColor(primitive: Gizmo3DDrawList.Primitive, r: number, g: number, b: number): void {
    const color = primitive.getColor(0);
    expect(color.getR()).toBeCloseTo(r, 6);
    expect(color.getG()).toBeCloseTo(g, 6);
    expect(color.getB()).toBeCloseTo(b, 6);
}

describe("DoomBspNodePainterTest", () => {
    it("framesThenPartitionThenArrowAndSquare", () => {
        // Arrange
        const list = new Gizmo3DDrawList();
        const partition = new DoomBspPartitionLine(new Vector2Dd(-100.0, 0.0), new Vector2Dd(100.0, 0.0));

        // Action
        DoomBspNodePainter.paintNode(list, node(), partition, 128.0, planCamera(), RED, BLUE);

        // Assert
        expect(list.getPrimitives()).toHaveLength(4);
        const rightFrame = list.getPrimitives()[0]!;
        const leftFrame = list.getPrimitives()[1]!;
        const line = list.getPrimitives()[2]!;
        const figure = list.getPrimitives()[3]!;
        expect(rightFrame.getNumberOfVertices()).toBe(4 * 6);
        expect(leftFrame.getNumberOfVertices()).toBe(4 * 6);
        expect(line.getNumberOfVertices()).toBe(6);
        expect(figure.getNumberOfVertices()).toBe(6 + 3 + 6);
        expectColor(rightFrame, 1.0, 0.0, 0.0);
        expectColor(leftFrame, 0.0, 0.0, 1.0);
        expectColor(line, 0.0, 1.0, 1.0);
        expectColor(figure, 1.0, 0.0, 1.0);
        for (let i = 0; i < figure.getNumberOfVertices(); i++) {
            expect(figure.getVertex(i).z()).toBeCloseTo(128.0, 6);
        }
        // The partition line is PARTITION_WIDTH pixels wide
        expect(Math.abs(line.getVertex(0).y())).toBeCloseTo(DoomBspNodePainter.PARTITION_WIDTH / 2.0, 6);
    });

    it("arrowEndsAtTheDirectionWithAFlatHead", () => {
        // Arrange
        const list = new Gizmo3DDrawList();

        // Action
        DoomBspNodePainter.paintNode(list, node(), null, 128.0, planCamera(), null, null);

        // Assert: the yellow frames and the figure, without the partition line
        expect(list.getPrimitives()).toHaveLength(3);
        expectColor(list.getPrimitives()[0]!, 1.0, 1.0, 0.0);
        const figure = list.getPrimitives()[2]!;
        const baseX = 64.0 - DoomBspNodePainter.HEAD_LENGTH;
        // The shaft goes from the origin to the base of the head
        expect(figure.getVertex(0).x()).toBeCloseTo(0.0, 6);
        expect(figure.getVertex(1).x()).toBeCloseTo(baseX, 6);
        // The head: the tip and the two corners of its base
        expect(figure.getVertex(6).x()).toBeCloseTo(64.0, 6);
        expect(figure.getVertex(6).y()).toBeCloseTo(0.0, 6);
        expect(figure.getVertex(7).x()).toBeCloseTo(baseX, 6);
        expect(figure.getVertex(7).y()).toBeCloseTo(DoomBspNodePainter.HEAD_WIDTH / 2.0, 6);
        expect(figure.getVertex(8).y()).toBeCloseTo(-DoomBspNodePainter.HEAD_WIDTH / 2.0, 6);
        // The square of the origin
        const half = DoomBspNodePainter.ORIGIN_SIZE / 2.0;
        expect(figure.getVertex(9).x()).toBeCloseTo(-half, 6);
        expect(figure.getVertex(9).y()).toBeCloseTo(-half, 6);
        expect(figure.getVertex(11).x()).toBeCloseTo(half, 6);
        expect(figure.getVertex(11).y()).toBeCloseTo(half, 6);
    });

    it("shortArrowKeepsAShaft", () => {
        // Arrange
        const list = new Gizmo3DDrawList();
        const shortNode = new DoomBspNode(
            new Vector2Di(0, 0),
            new Vector2Di(0, 20),
            new Bounds2Di(),
            new Bounds2Di(),
            0,
            1,
        );

        // Action
        DoomBspNodePainter.paintNode(list, shortNode, null, 0.0, planCamera(), null, null);

        // Assert: empty boxes have no frames, and the head is half of the arrow
        expect(list.getPrimitives()).toHaveLength(1);
        const figure = list.getPrimitives()[0]!;
        expect(figure.getVertex(6).y()).toBeCloseTo(20.0, 6);
        expect(figure.getVertex(7).y()).toBeCloseTo(10.0, 6);
    });

    it("labelsOfTheNodeAndOfItsFrames", () => {
        // Arrange
        const labels = new Gizmo2DDrawList();

        // Action
        DoomBspNodePainter.paintLabels(labels, 5, false, node(), 128.0, planCamera(), RED, BLUE);

        // Assert
        const primitives = labels.getPrimitivesInDrawingOrder();
        expect(primitives).toHaveLength(3);
        expect(primitives[0]!.getText()).toBe("5");
        expect(primitives[1]!.getText()).toBe("right: 0");
        expect(primitives[1]!.getColor().getR()).toBeCloseTo(1.0, 6);
        expect(primitives[2]!.getColor().getB()).toBeCloseTo(1.0, 6);
        expect(primitives[2]!.getText()).toBe("left: 1");
        // The number is at the right of the square, in the middle of the view
        expect(primitives[0]!.getX(0)).toBeCloseTo(
            200.0 + DoomBspNodePainter.ORIGIN_SIZE / 2.0 + DoomBspNodePainter.LABEL_GAP,
            3,
        );
    });

    it("theRootSaysItIs", () => {
        // Arrange
        const labels = new Gizmo2DDrawList();

        // Action
        DoomBspNodePainter.paintLabels(labels, 237, true, node(), 128.0, planCamera(), null, null);

        // Assert
        expect(labels.getPrimitivesInDrawingOrder()[0]!.getText()).toBe("237 (root)");
        expect(DoomBspNodePainter.getName(12, false)).toBe("12");
        expect(DoomBspNodePainter.getChildName(258)).toBe("258");
        expect(DoomBspNodePainter.getChildName(59 | DoomBspNode.LEAF_FLAG)).toBe("s59");
    });
});
