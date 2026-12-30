import { ColorRgb } from "../common/color/ColorRgb.js";
import type { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import type { Torus } from "../environment/geometry/volume/Torus.js";
import { GeometryTessellator } from "./GeometryTessellator.js";
import type { Gizmo3DDrawList } from "./gizmo/Gizmo3DDrawList.js";
import type { GizmoPrimitiveSink } from "./gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.TorusPainter`.

Points, wires and vertex normals of a torus, on the grid of majorSegments x
minorSegments points at the angles w = 2 pi i / majorSegments (along the
major circle) and v = 2 pi j / minorSegments (along the minor circle), see
`GeometryTessellator.torusPoint` and `GeometryTessellator.torusNormal`. Its
surface is `GeometryTessellator.tessellateTorus` on the same grid.
*/
export class TorusPainter {
    public static readonly POINT_COLOR: ColorRgb = new ColorRgb(1, 0, 0);
    public static readonly WIRE_COLOR: ColorRgb = new ColorRgb(1, 1, 1);
    public static readonly NORMAL_COLOR: ColorRgb = new ColorRgb(1, 1, 0);
    /// Length of the vertex normals
    public static readonly NORMAL_LENGTH: number = 0.1;
    public static readonly POINT_SIZE: number = 1.0;
    public static readonly LINE_WIDTH: number = 1.0;

    private constructor() {}

    /// BORROW: `torusRef`: valid during the call
    private static pointAt(
        torusRef: Torus,
        i: number,
        j: number,
        majorSegments: number,
        minorSegments: number,
    ): Vector3Dd {
        return GeometryTessellator.torusPoint(
            torusRef.getMajorRadius(),
            torusRef.getMinorRadius(),
            (2 * Math.PI * i) / majorSegments,
            (2 * Math.PI * j) / minorSegments,
        );
    }

    /**
    Adds a point for each point of the grid, row by row along the major
    circle.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call
    public static paintPoints(
        outRef: Gizmo3DDrawList,
        torusRef: Torus,
        majorSegments: number,
        minorSegments: number,
    ): void {
        for (let i: number = 0; i < majorSegments; i++) {
            for (let j: number = 0; j < minorSegments; j++) {
                outRef.addPoint(
                    TorusPainter.pointAt(torusRef, i, j, majorSegments, minorSegments),
                    TorusPainter.POINT_COLOR,
                    TorusPainter.POINT_SIZE,
                    0.0,
                );
            }
        }
    }

    /**
    Adds, for each point (i, j) of the grid, the segment to (i, j + 1) along
    the minor circle, then the segment to (i + 1, j) along the major circle.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call
    public static paintWires(
        outRef: GizmoPrimitiveSink,
        torusRef: Torus,
        majorSegments: number,
        minorSegments: number,
    ): void {
        for (let i: number = 0; i < majorSegments; i++) {
            for (let j: number = 0; j < minorSegments; j++) {
                const p: Vector3Dd = TorusPainter.pointAt(torusRef, i, j, majorSegments, minorSegments);
                outRef.addSegment(
                    p,
                    TorusPainter.pointAt(torusRef, i, j + 1, majorSegments, minorSegments),
                    TorusPainter.WIRE_COLOR,
                    TorusPainter.LINE_WIDTH,
                    0.0,
                );
                outRef.addSegment(
                    p,
                    TorusPainter.pointAt(torusRef, i + 1, j, majorSegments, minorSegments),
                    TorusPainter.WIRE_COLOR,
                    TorusPainter.LINE_WIDTH,
                    0.0,
                );
            }
        }
    }

    /**
    Adds, for each point of the grid, a segment of `NORMAL_LENGTH` along its
    unit normal.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call
    public static paintVertexNormals(
        outRef: GizmoPrimitiveSink,
        torusRef: Torus,
        majorSegments: number,
        minorSegments: number,
    ): void {
        for (let i: number = 0; i < majorSegments; i++) {
            const w: number = (2 * Math.PI * i) / majorSegments;
            for (let j: number = 0; j < minorSegments; j++) {
                const v: number = (2 * Math.PI * j) / minorSegments;
                const p: Vector3Dd = TorusPainter.pointAt(torusRef, i, j, majorSegments, minorSegments);
                const n: Vector3Dd = GeometryTessellator.torusNormal(w, v);
                outRef.addSegment(
                    p,
                    p.add(n.multiply(TorusPainter.NORMAL_LENGTH)),
                    TorusPainter.NORMAL_COLOR,
                    TorusPainter.LINE_WIDTH,
                    0.0,
                );
            }
        }
    }
}
