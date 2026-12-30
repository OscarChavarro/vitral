// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLineTest.java
import { describe, expect, it } from "vitest";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomBspNode } from "vsdk/toolkit/environment/geometry/doom/DoomBspNode.js";
import { DoomBspPartitionLine } from "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.js";

// Partition lines clipped to the window from (0, 0) to (128, 64).

const WINDOW = new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(128, 64));

function node(x: number, y: number, dx: number, dy: number): DoomBspNode {
    return new DoomBspNode(new Vector2Di(x, y), new Vector2Di(dx, dy), new Bounds2Di(), new Bounds2Di(), 0, 0);
}

function expectPoint(x: number, y: number, expectedX: number, expectedY: number): void {
    expect(x).toBeCloseTo(expectedX, 9);
    expect(y).toBeCloseTo(expectedY, 9);
}

describe("DoomBspPartitionLineTest", () => {
    it("verticalLineCrossesTheWindow", () => {
        // Action
        const line = DoomBspPartitionLine.clip(node(32, 16, 0, -8), WINDOW)!;

        // Assert: from the top to the bottom, as the direction goes
        expectPoint(line.getStart().x(), line.getStart().y(), 32.0, 64.0);
        expectPoint(line.getEnd().x(), line.getEnd().y(), 32.0, 0.0);
    });

    it("diagonalLineFromOutsideTheWindow", () => {
        // Action: the line y = x, through (-100, -100) with direction (16, 16)
        const line = DoomBspPartitionLine.clip(node(-100, -100, 16, 16), WINDOW)!;

        // Assert
        expectPoint(line.getStart().x(), line.getStart().y(), 0.0, 0.0);
        expectPoint(line.getEnd().x(), line.getEnd().y(), 64.0, 64.0);
    });

    it("lineThatMissesTheWindowOrHasNoDirection", () => {
        // Assert
        expect(DoomBspPartitionLine.clip(node(0, 100, 1, 0), WINDOW)).toBeNull();
        expect(DoomBspPartitionLine.clip(node(10, 10, 0, 0), WINDOW)).toBeNull();
    });
});
