// VSDK classes
import {
    Integer,
    JavaMath,
    type Polygon2D,
    type PolygonTriangulation,
    type RGBImageUncompressed,
    RGBPixel,
    Rasterizer2D,
    VSDK,
    type Vector2Dd,
} from "@vitral/base";

// Application classes
import type { RenderTransform } from "../model/RenderTransform.js";
import { PolygonRasterizer } from "./PolygonRasterizer.js";

export class TriangleRasterizer {
    private static readonly PALETTE_SIZE: number = 8;
    private static readonly TRIANGLE_FILL_PALETTE: readonly (readonly [number, number, number])[] = [
        [210, 90, 90],
        [90, 200, 90],
        [90, 90, 220],
        [210, 200, 80],
        [80, 200, 200],
        [200, 80, 200],
        [200, 140, 60],
        [140, 80, 200],
    ];

    private static fillColorOf(triangleIndex: number): RGBPixel {
        const entry = TriangleRasterizer.TRIANGLE_FILL_PALETTE[triangleIndex % TriangleRasterizer.PALETTE_SIZE]!;
        const color: RGBPixel = new RGBPixel();
        color.r = VSDK.unsigned8BitInteger2signedByte(entry[0]);
        color.g = VSDK.unsigned8BitInteger2signedByte(entry[1]);
        color.b = VSDK.unsigned8BitInteger2signedByte(entry[2]);
        return color;
    }

    private static fillTriangle(
        image: RGBImageUncompressed,
        x0: number,
        y0: number,
        x1: number,
        y1: number,
        x2: number,
        y2: number,
        color: RGBPixel,
    ): void {
        const yMin: number = JavaMath.max(0, JavaMath.min(y0, JavaMath.min(y1, y2)));
        const yMax: number = JavaMath.min(image.getYSize() - 1, JavaMath.max(y0, JavaMath.max(y1, y2)));
        const vertices: number[][] = [
            [x0, y0],
            [x1, y1],
            [x2, y2],
        ];

        for (let y = yMin; y <= yMax; ++y) {
            let xMin: number = Integer.MAX_VALUE;
            let xMax: number = Integer.MIN_VALUE;

            for (let edgeIndex = 0; edgeIndex < 3; ++edgeIndex) {
                const ax: number = vertices[edgeIndex]![0]!;
                const ay: number = vertices[edgeIndex]![1]!;
                const bx: number = vertices[(edgeIndex + 1) % 3]![0]!;
                const by: number = vertices[(edgeIndex + 1) % 3]![1]!;

                if (ay === by) {
                    if (ay === y) {
                        xMin = JavaMath.min(xMin, JavaMath.min(ax, bx));
                        xMax = JavaMath.max(xMax, JavaMath.max(ax, bx));
                    }
                } else if ((ay <= y && y <= by) || (by <= y && y <= ay)) {
                    const interpolationFactor: number = (y - ay) / (by - ay);
                    const xIntersection: number = Math.trunc(ax + interpolationFactor * (bx - ax));
                    xMin = JavaMath.min(xMin, xIntersection);
                    xMax = JavaMath.max(xMax, xIntersection);
                }
            }

            if (xMin > xMax) {
                continue;
            }

            xMin = JavaMath.max(0, xMin);
            xMax = JavaMath.min(image.getXSize() - 1, xMax);

            for (let x = xMin; x <= xMax; ++x) {
                image.putPixelRgb(x, y, color);
            }
        }
    }

    public static renderTriangulatedPolygon(
        image: RGBImageUncompressed,
        polygon: Polygon2D,
        triangulation: PolygonTriangulation,
        transform: RenderTransform,
        borderColor: RGBPixel,
    ): void {
        const edgeColor: RGBPixel = new RGBPixel();
        edgeColor.r = VSDK.unsigned8BitInteger2signedByte(255);
        edgeColor.g = VSDK.unsigned8BitInteger2signedByte(255);
        edgeColor.b = VSDK.unsigned8BitInteger2signedByte(255);

        for (let i = 0; i < triangulation.getTriangleCount(); ++i) {
            const vertexA: Vector2Dd = triangulation.getTriangleVertex(i, 0);
            const vertexB: Vector2Dd = triangulation.getTriangleVertex(i, 1);
            const vertexC: Vector2Dd = triangulation.getTriangleVertex(i, 2);

            const ax: number = Math.trunc(transform.projectX(vertexA.x()));
            const ay: number = Math.trunc(transform.projectY(vertexA.y()));
            const bx: number = Math.trunc(transform.projectX(vertexB.x()));
            const by: number = Math.trunc(transform.projectY(vertexB.y()));
            const cx: number = Math.trunc(transform.projectX(vertexC.x()));
            const cy: number = Math.trunc(transform.projectY(vertexC.y()));

            const fillColor: RGBPixel = TriangleRasterizer.fillColorOf(i);
            TriangleRasterizer.fillTriangle(image, ax, ay, bx, by, cx, cy, fillColor);
            Rasterizer2D.drawLine(image, ax, ay, bx, by, edgeColor);
            Rasterizer2D.drawLine(image, bx, by, cx, cy, edgeColor);
            Rasterizer2D.drawLine(image, cx, cy, ax, ay, edgeColor);
        }

        PolygonRasterizer.renderPolygonBorder(image, polygon, transform, borderColor);
    }
}
