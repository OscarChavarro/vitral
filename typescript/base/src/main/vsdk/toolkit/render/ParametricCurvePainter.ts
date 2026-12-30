import { VSDK } from "../common/VSDK.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import { ParametricCurve } from "../environment/geometry/curve/ParametricCurve.js";
import type { GizmoPrimitiveSink } from "./gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.ParametricCurvePainter`.

Line sets that present a `ParametricCurve`: each segment of the curve
(segments ending at a `BREAK` point are skipped, as the point after them) is
approximated by the polyline of `ParametricCurve.calculatePoints`.

- `paintPolylines`: the polylines (unlit, one color).
- `paintVertexCrosses`: the vertices of the polylines as small crosses
  along the three axes (the points of a curve).
- `paintControlPoints`: the control points of the curve as crosses on the
  xy plane, and the lines from each point to its tangent (Bezier and
  Hermite) points; `paintPointCrosses` the first point of each element of a
  list of control points.
- `calculateInteriorContours`: the closed contours that bound the interior
  of a planar curve (i.e. a glyph), split at each `BREAK`, for a polygon
  tessellator.

Java's `ArrayList`s are arrays here.
*/
export class ParametricCurvePainter {
    public static readonly LINE_WIDTH: number = 1.0;
    public static readonly VERTEX_CROSS_COLOR: ColorRgb = new ColorRgb(1, 0, 0);
    /// Half size of the vertex crosses, relative to the size of the curve
    public static readonly VERTEX_CROSS_SIZE_FACTOR: number = 0.01;
    public static readonly VERTEX_CROSS_LINE_WIDTH: number = 2.0;
    /// Half size of the control point crosses
    public static readonly CONTROL_POINT_HALF_SIZE: number = 0.02;
    public static readonly CONTROL_LINE_COLOR: ColorRgb = new ColorRgb(1, 1, 0);
    public static readonly CONTROL_CENTER_POINT_COLOR: ColorRgb = new ColorRgb(1, 0, 0);
    public static readonly CONTROL_TANGENT_POINT_COLOR: ColorRgb = new ColorRgb(0, 1, 0);

    private constructor() {}

    /**
    @param curveRef a curve
    @return the polylines of its segments, in order (none if it has less
    than two points)
    */
    /// BORROW: `curveRef`: valid during the call
    public static calculatePolylines(curveRef: ParametricCurve | null): Vector3Dd[][] {
        const polylines: Vector3Dd[][] = [];

        if (curveRef === null || curveRef.getTypes() === null) {
            return polylines;
        }
        for (let i: number = 1; i < curveRef.getTypes().length; i++) {
            if (curveRef.getTypes()[i] === ParametricCurve.BREAK) {
                i++;
                continue;
            }
            polylines.push(curveRef.calculatePoints(i, false));
        }
        return polylines;
    }

    /**
    Adds the segments of the polylines of the curve.
    */
    /// BORROW: `outRef`, `curveRef`: valid during the call
    public static paintPolylines(outRef: GizmoPrimitiveSink, curveRef: ParametricCurve | null, color: ColorRgb): void {
        for (const polyline of ParametricCurvePainter.calculatePolylines(curveRef)) {
            for (let j: number = 0; j + 1 < polyline.length; j++) {
                outRef.addSegment(polyline[j]!, polyline[j + 1]!, color, ParametricCurvePainter.LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds, for each vertex of the polylines, segments along x, y and z
    centered at it, of half size `VERTEX_CROSS_SIZE_FACTOR` times the largest
    side of the bounding box of the vertices.
    */
    /// BORROW: `outRef`, `curveRef`: valid during the call
    public static paintVertexCrosses(outRef: GizmoPrimitiveSink, curveRef: ParametricCurve | null): void {
        const vertices: Vector3Dd[] = [];
        for (const polyline of ParametricCurvePainter.calculatePolylines(curveRef)) {
            vertices.push(...polyline);
        }
        if (vertices.length === 0) {
            return;
        }
        const minmax: number[] = [
            Number.MAX_VALUE,
            Number.MAX_VALUE,
            Number.MAX_VALUE,
            -Number.MAX_VALUE,
            -Number.MAX_VALUE,
            -Number.MAX_VALUE,
        ];
        for (const v of vertices) {
            minmax[0] = Math.min(minmax[0]!, v.x());
            minmax[1] = Math.min(minmax[1]!, v.y());
            minmax[2] = Math.min(minmax[2]!, v.z());
            minmax[3] = Math.max(minmax[3]!, v.x());
            minmax[4] = Math.max(minmax[4]!, v.y());
            minmax[5] = Math.max(minmax[5]!, v.z());
        }
        const size: number = Math.max(
            minmax[3]! - minmax[0]!,
            Math.max(minmax[4]! - minmax[1]!, minmax[5]! - minmax[2]!),
        );
        const h: number = Math.max(size, 1e-6) * ParametricCurvePainter.VERTEX_CROSS_SIZE_FACTOR;
        const axes: Vector3Dd[] = [new Vector3Dd(h, 0, 0), new Vector3Dd(0, h, 0), new Vector3Dd(0, 0, h)];

        for (const v of vertices) {
            for (const a of axes) {
                outRef.addSegment(
                    v.subtract(a),
                    v.add(a),
                    ParametricCurvePainter.VERTEX_CROSS_COLOR,
                    ParametricCurvePainter.VERTEX_CROSS_LINE_WIDTH,
                    0.0,
                );
            }
        }
    }

    /**
    Adds an x shaped cross on the xy plane, of half size
    `CONTROL_POINT_HALF_SIZE`, centered at p: the segment from (+h, -h) to
    (-h, +h), then the one from (+h, +h) to (-h, -h).
    */
    /// BORROW: `outRef`: valid during the call
    public static paintCross(outRef: GizmoPrimitiveSink, p: Vector3Dd, color: ColorRgb): void {
        const h: number = ParametricCurvePainter.CONTROL_POINT_HALF_SIZE;
        outRef.addSegment(
            new Vector3Dd(p.x() + h, p.y() - h, p.z()),
            new Vector3Dd(p.x() - h, p.y() + h, p.z()),
            color,
            ParametricCurvePainter.LINE_WIDTH,
            0.0,
        );
        outRef.addSegment(
            new Vector3Dd(p.x() + h, p.y() + h, p.z()),
            new Vector3Dd(p.x() - h, p.y() - h, p.z()),
            color,
            ParametricCurvePainter.LINE_WIDTH,
            0.0,
        );
    }

    /**
    Adds the mark of the first control point: the closed line through
    (-h, -h), (+h, -h), (-h, +h), (+h, +h) around p (an hourglass).
    */
    /// BORROW: `outRef`: valid during the call
    public static paintFirstPointMark(outRef: GizmoPrimitiveSink, p: Vector3Dd, color: ColorRgb): void {
        const h: number = ParametricCurvePainter.CONTROL_POINT_HALF_SIZE;
        const strip: Vector3Dd[] = [
            new Vector3Dd(p.x() - h, p.y() - h, p.z()),
            new Vector3Dd(p.x() + h, p.y() - h, p.z()),
            new Vector3Dd(p.x() - h, p.y() + h, p.z()),
            new Vector3Dd(p.x() + h, p.y() + h, p.z()),
            new Vector3Dd(p.x() - h, p.y() - h, p.z()),
        ];
        for (let i: number = 0; i + 1 < strip.length; i++) {
            outRef.addSegment(strip[i]!, strip[i + 1]!, color, ParametricCurvePainter.LINE_WIDTH, 0.0);
        }
    }

    /**
    Adds a cross at the first point of each element of the list.
    */
    /// BORROW: `outRef`: valid during the call
    public static paintPointCrosses(outRef: GizmoPrimitiveSink, points: readonly (readonly Vector3Dd[])[]): void {
        for (let i: number = 0; i < points.length; i++) {
            ParametricCurvePainter.paintCross(
                outRef,
                points[i]![0]!,
                ParametricCurvePainter.CONTROL_CENTER_POINT_COLOR,
            );
        }
    }

    /**
    Adds a cross at the center point of an element and, for each tangent
    point given, a cross at it and the line from the center point to it.
    */
    /// BORROW: `outRef`, `tangentPointsRef`: valid during the call
    private static paintElement(
        outRef: GizmoPrimitiveSink,
        element: readonly Vector3Dd[],
        tangentPointsRef: readonly number[],
        lineColor: ColorRgb,
        centerPointColor: ColorRgb,
        tangentPointColor: ColorRgb,
    ): void {
        ParametricCurvePainter.paintCross(outRef, element[0]!, centerPointColor);
        for (const t of tangentPointsRef) {
            ParametricCurvePainter.paintCross(outRef, element[t]!, tangentPointColor);
            outRef.addSegment(element[0]!, element[t]!, lineColor, ParametricCurvePainter.LINE_WIDTH, 0.0);
        }
    }

    /**
    Adds the control points of the curve: for each point, a cross at it and,
    for Bezier and Hermite points, crosses at its tangent points (the
    outgoing one for the first point, the incoming one for the last point,
    both otherwise) and lines from the point to them; then the mark of the
    first point (see `paintFirstPointMark`).
    */
    /// BORROW: `outRef`, `curveRef`: valid during the call
    public static paintControlPoints(
        outRef: GizmoPrimitiveSink,
        curveRef: ParametricCurve | null,
        lineColor: ColorRgb,
        centerPointColor: ColorRgb,
        tangentPointColor: ColorRgb,
    ): void {
        if (curveRef === null || curveRef.getTypes() === null || curveRef.getTypes().length === 0) {
            return;
        }
        const last: number = curveRef.getTypes().length - 1;

        for (let i: number = 0; i <= last; i++) {
            const type: number = curveRef.getTypes()[i]!;
            const element: Vector3Dd[] = curveRef.getPoints()[i]!;

            if (type === ParametricCurve.BEZIER || type === ParametricCurve.HERMITE) {
                let tangents: number[];
                if (i === 0) {
                    tangents = [2];
                } else if (i === last) {
                    tangents = [1];
                } else {
                    tangents = [1, 2];
                }
                ParametricCurvePainter.paintElement(
                    outRef,
                    element,
                    tangents,
                    lineColor,
                    centerPointColor,
                    tangentPointColor,
                );
            } else {
                ParametricCurvePainter.paintCross(outRef, element[0]!, centerPointColor);
            }
            if (i === 0) {
                ParametricCurvePainter.paintFirstPointMark(outRef, element[0]!, centerPointColor);
            }
        }
    }

    /**
    @param curveRef a planar curve
    @return the contours of its interior: the vertices of its polylines, a
    new contour after each `BREAK`, skipping each vertex closer than
    `VSDK.EPSILON` to the previous one or to the first one of its contour
    (empty contours are not given)
    */
    /// BORROW: `curveRef`: valid during the call
    public static calculateInteriorContours(curveRef: ParametricCurve | null): Vector3Dd[][] {
        const contours: Vector3Dd[][] = [];
        let contour: Vector3Dd[] = [];

        if (curveRef === null || curveRef.getTypes() === null) {
            return contours;
        }
        for (let i: number = 1; i < curveRef.getTypes().length; i++) {
            if (curveRef.getTypes()[i] === ParametricCurve.BREAK) {
                i++;
                if (contour.length > 0) {
                    contours.push(contour);
                }
                contour = [];
                continue;
            }
            const polyline: Vector3Dd[] = curveRef.calculatePoints(i, false);

            for (const v of polyline) {
                if (contour.length === 0) {
                    contour.push(v);
                } else if (
                    Vector3Dd.distance(v, contour[contour.length - 1]!) > VSDK.EPSILON &&
                    Vector3Dd.distance(v, contour[0]!) > VSDK.EPSILON
                ) {
                    contour.push(v);
                }
            }
        }
        if (contour.length > 0) {
            contours.push(contour);
        }
        return contours;
    }
}
