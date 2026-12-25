import type { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../common/linealAlgebra/Vector3Dd.js";
import type { Polygon2D } from "../environment/geometry/surface/polygon/Polygon2D.js";
import type { RendererConfiguration } from "../environment/material/RendererConfiguration.js";
import type { Gizmo3DDrawList } from "./gizmo/Gizmo3DDrawList.js";

/**
Port of `vsdk.toolkit.render.Polygon2DPainter`.

Line and point presentations of a `Polygon2D`, shared by every adapter that
draws them. The polygon lies on the plane y = 0 of the space: its point
(x, y) is the point (x, 0, y) (see `toSpace`).

- `paintContours`: the closed outline of each contour of more than one
  vertex, `CONTOUR_LINE_WIDTH` pixels wide.
- `paintVertices`: the vertices of every contour, of `VERTEX_POINT_SIZE`
  pixels.

The filled polygon (a tessellation of its contours) is left to the
adapters.
*/
export class Polygon2DPainter {
    public static readonly CONTOUR_LINE_WIDTH = 2.0;
    public static readonly VERTEX_POINT_SIZE = 8.0;

    private constructor() {}

    /**
    @param x first coordinate of a point of the polygon
    @param y second coordinate of a point of the polygon
    @return the point in space, on the plane y = 0
    */
    public static toSpace(x: number, y: number): Vector3Dd {
        return new Vector3Dd(x, 0.0, y);
    }

    /**
    Adds the contours, if the configuration asks for wires, and then the
    vertices, if it asks for points.
    @param out list receiving the primitives
    @param polygon the polygon
    @param quality the configuration
    @param color color of the lines and points
    */
    public static paint(
        out: Gizmo3DDrawList | null,
        polygon: Polygon2D | null,
        quality: RendererConfiguration | null,
        color: ColorRgb,
    ): void {
        if (out === null || polygon === null || quality === null) {
            return;
        }
        if (quality.isWiresSet()) {
            Polygon2DPainter.paintContours(out, polygon, color);
        }
        if (quality.isPointsSet()) {
            Polygon2DPainter.paintVertices(out, polygon, color);
        }
    }

    /**
    Adds the segments of each contour of more than one vertex, from each
    vertex to the next one, and from the last one to the first one.
    */
    public static paintContours(out: Gizmo3DDrawList, polygon: Polygon2D, color: ColorRgb): void {
        for (const contour of polygon.getLoops()) {
            if (contour.getVertices().length < 2) {
                continue;
            }
            const n = contour.getVertices().length;
            for (let j = 0; j < n; j++) {
                const next = (j + 1) % n;
                out.addSegment(
                    Polygon2DPainter.toSpace(contour.getVertices()[j]!.getX(), contour.getVertices()[j]!.getY()),
                    Polygon2DPainter.toSpace(contour.getVertices()[next]!.getX(), contour.getVertices()[next]!.getY()),
                    color,
                    Polygon2DPainter.CONTOUR_LINE_WIDTH,
                    0.0,
                );
            }
        }
    }

    /**
    Adds the vertices of every contour.
    */
    public static paintVertices(out: Gizmo3DDrawList, polygon: Polygon2D, color: ColorRgb): void {
        for (const contour of polygon.getLoops()) {
            for (const vertex of contour.getVertices()) {
                out.addPoint(
                    Polygon2DPainter.toSpace(vertex.getX(), vertex.getY()),
                    color,
                    Polygon2DPainter.VERTEX_POINT_SIZE,
                    0.0,
                );
            }
        }
    }
}
