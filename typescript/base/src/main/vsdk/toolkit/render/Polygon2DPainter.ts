import type { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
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
    @param outRef list receiving the primitives
    @param polygonRef the polygon
    @param qualityRef the configuration
    @param color color of the lines and points
    */
    /// BORROW: `outRef`, `polygonRef`, `qualityRef`: valid during the call
    public static paint(
        outRef: Gizmo3DDrawList | null,
        polygonRef: Polygon2D | null,
        qualityRef: RendererConfiguration | null,
        color: ColorRgb,
    ): void {
        if (outRef === null || polygonRef === null || qualityRef === null) {
            return;
        }
        if (qualityRef.isWiresSet()) {
            Polygon2DPainter.paintContours(outRef, polygonRef, color);
        }
        if (qualityRef.isPointsSet()) {
            Polygon2DPainter.paintVertices(outRef, polygonRef, color);
        }
    }

    /**
    Adds the segments of each contour of more than one vertex, from each
    vertex to the next one, and from the last one to the first one.
    */
    /// BORROW: `outRef`, `polygonRef`: valid during the call
    public static paintContours(outRef: Gizmo3DDrawList, polygonRef: Polygon2D, color: ColorRgb): void {
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const contourRef of polygonRef.getLoops()) {
            if (contourRef.getVertices().length < 2) {
                continue;
            }
            const n = contourRef.getVertices().length;
            for (let j = 0; j < n; j++) {
                const next = (j + 1) % n;
                outRef.addSegment(
                    Polygon2DPainter.toSpace(contourRef.getVertices()[j]!.getX(), contourRef.getVertices()[j]!.getY()),
                    Polygon2DPainter.toSpace(
                        contourRef.getVertices()[next]!.getX(),
                        contourRef.getVertices()[next]!.getY(),
                    ),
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
    /// BORROW: `outRef`, `polygonRef`: valid during the call
    public static paintVertices(outRef: Gizmo3DDrawList, polygonRef: Polygon2D, color: ColorRgb): void {
        /// BORROW: element of `polygonRef.getLoops()`; valid in this function
        for (const contourRef of polygonRef.getLoops()) {
            for (const vertex of contourRef.getVertices()) {
                outRef.addPoint(
                    Polygon2DPainter.toSpace(vertex.getX(), vertex.getY()),
                    color,
                    Polygon2DPainter.VERTEX_POINT_SIZE,
                    0.0,
                );
            }
        }
    }
}
