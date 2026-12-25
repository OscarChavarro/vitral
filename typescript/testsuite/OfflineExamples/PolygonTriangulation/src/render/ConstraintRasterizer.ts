// VSDK classes
import {
    type PolygonTriangulation,
    type RGBImageUncompressed,
    type RGBPixel,
    Rasterizer2D,
    type TriangulationConstraints,
} from "@vitral/base";

// Application classes
import type { RenderTransform } from "../model/RenderTransform.js";

/**
Draws the constraints of a triangulation: the segments as lines and the points
as small squares.
*/
export class ConstraintRasterizer {
    private static readonly POINT_RADIUS: number = 2;

    private static drawPoint(
        image: RGBImageUncompressed,
        x: number,
        y: number,
        transform: RenderTransform,
        color: RGBPixel,
    ): void {
        const centerX: number = Math.trunc(transform.projectX(x));
        const centerY: number = Math.trunc(transform.projectY(y));
        const radius: number = ConstraintRasterizer.POINT_RADIUS;
        for (let i = -radius; i <= radius; ++i) {
            Rasterizer2D.drawLine(image, centerX - radius, centerY + i, centerX + radius, centerY + i, color);
        }
    }

    private static drawThickLine(
        image: RGBImageUncompressed,
        x0: number,
        y0: number,
        x1: number,
        y1: number,
        color: RGBPixel,
    ): void {
        Rasterizer2D.drawLine(image, x0, y0, x1, y1, color);
        Rasterizer2D.drawLine(image, x0 + 1, y0, x1 + 1, y1, color);
        Rasterizer2D.drawLine(image, x0, y0 + 1, x1, y1 + 1, color);
    }

    /** The segments and the points as they were given. */
    public static renderConstraints(
        image: RGBImageUncompressed,
        constraints: TriangulationConstraints,
        transform: RenderTransform,
        color: RGBPixel,
    ): void {
        for (let i = 0; i < constraints.getSegmentCount(); ++i) {
            const start = constraints.getSegmentStart(i);
            const end = constraints.getSegmentEnd(i);
            ConstraintRasterizer.drawThickLine(
                image,
                Math.trunc(transform.projectX(start.x())),
                Math.trunc(transform.projectY(start.y())),
                Math.trunc(transform.projectX(end.x())),
                Math.trunc(transform.projectY(end.y())),
                color,
            );
        }
        for (let i = 0; i < constraints.getPointCount(); ++i) {
            ConstraintRasterizer.drawPoint(
                image,
                constraints.getPoint(i).x(),
                constraints.getPoint(i).y(),
                transform,
                color,
            );
        }
    }

    /** The triangle edges on a segment, and the vertices of the points. */
    public static renderConstrainedEdges(
        image: RGBImageUncompressed,
        constraints: TriangulationConstraints,
        triangulation: PolygonTriangulation,
        transform: RenderTransform,
        color: RGBPixel,
    ): void {
        for (let triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
            for (let corner = 0; corner < 3; ++corner) {
                if (triangulation.getTriangleEdgeSegment(triangle, corner) < 0) {
                    continue;
                }
                const start = triangulation.getTriangleVertex(triangle, corner);
                const end = triangulation.getTriangleVertex(triangle, (corner + 1) % 3);
                ConstraintRasterizer.drawThickLine(
                    image,
                    Math.trunc(transform.projectX(start.x())),
                    Math.trunc(transform.projectY(start.y())),
                    Math.trunc(transform.projectX(end.x())),
                    Math.trunc(transform.projectY(end.y())),
                    color,
                );
            }
        }
        for (let i = 0; i < constraints.getPointCount(); ++i) {
            const vertex: number = triangulation.getPointVertexIndex(i);
            if (vertex >= 0) {
                ConstraintRasterizer.drawPoint(
                    image,
                    triangulation.getVertex(vertex).x(),
                    triangulation.getVertex(vertex).y(),
                    transform,
                    color,
                );
            }
        }
    }
}
