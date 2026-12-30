import { ColorRgb } from "../common/color/ColorRgb.js";
import type { Matrix4x4d } from "../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import type { GizmoPrimitiveSink } from "./gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.MatrixAxesPainter`.

Presentation of a transformation matrix, shared by every adapter that draws
it: the images of its three unit axes, from its translation, as one pixel
wide segments in `X_COLOR`, `Y_COLOR` and `Z_COLOR`.
*/
export class MatrixAxesPainter {
    public static readonly X_COLOR = new ColorRgb(1, 0, 0);
    public static readonly Y_COLOR = new ColorRgb(0, 1, 0);
    public static readonly Z_COLOR = new ColorRgb(0, 0, 1);

    private constructor() {}

    /**
    Adds the segments of the x, y and z axes, in that order.
    @param outRef sink receiving the segments
    @param a the matrix
    */
    /// BORROW: `outRef`: valid during the call
    public static paint(outRef: GizmoPrimitiveSink | null, a: Matrix4x4d | null): void {
        if (outRef === null || a === null) {
            return;
        }
        const origin = new Vector3Dd(a.get(0, 3), a.get(1, 3), a.get(2, 3));

        MatrixAxesPainter.addAxis(outRef, a, origin, 0, MatrixAxesPainter.X_COLOR);
        MatrixAxesPainter.addAxis(outRef, a, origin, 1, MatrixAxesPainter.Y_COLOR);
        MatrixAxesPainter.addAxis(outRef, a, origin, 2, MatrixAxesPainter.Z_COLOR);
    }

    /// BORROW: `outRef`: valid during the call
    private static addAxis(
        outRef: GizmoPrimitiveSink,
        a: Matrix4x4d,
        origin: Vector3Dd,
        column: number,
        color: ColorRgb,
    ): void {
        const end = new Vector3Dd(
            origin.x() + a.get(0, column),
            origin.y() + a.get(1, column),
            origin.z() + a.get(2, column),
        );

        outRef.addSegment(origin, end, color, 1.0, 0.0);
    }
}
