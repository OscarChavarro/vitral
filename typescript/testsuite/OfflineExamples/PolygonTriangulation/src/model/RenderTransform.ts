// VSDK classes
import { Double, JavaMath, type Polygon2D } from "@vitral/base";

// Application classes
import type { PolygonModel } from "./PolygonModel.js";

/**
Immutable transformation from the coordinates of the polygon to the pixels of
the image.
*/
export class RenderTransform {
    private static readonly EPSILON: number = 1e-9;
    private static readonly DEFAULT_IMAGE_MARGIN: number = 10;

    private readonly minX: number;
    private readonly minY: number;
    private readonly scale: number;
    private readonly offsetX: number;
    private readonly offsetY: number;

    public constructor(minX: number, minY: number, scale: number, offsetX: number, offsetY: number) {
        this.minX = minX;
        this.minY = minY;
        this.scale = scale;
        this.offsetX = offsetX;
        this.offsetY = offsetY;
    }

    /** Centers the polygon and its constraints in the left zone of the image. */
    public static compute(polygon: Polygon2D, model: PolygonModel): RenderTransform {
        let minX: number = Double.MAX_VALUE;
        let minY: number = Double.MAX_VALUE;
        let maxX: number = -Double.MAX_VALUE;
        let maxY: number = -Double.MAX_VALUE;

        for (const contour of polygon.getLoops()) {
            for (const vertex of contour.getVertices()) {
                minX = JavaMath.min(minX, vertex.getX());
                minY = JavaMath.min(minY, vertex.getY());
                maxX = JavaMath.max(maxX, vertex.getX());
                maxY = JavaMath.max(maxY, vertex.getY());
            }
        }
        const constraints = model.getConstraints();
        for (let i = 0; i < 2 * constraints.getSegmentCount() + constraints.getPointCount(); ++i) {
            const point =
                i < 2 * constraints.getSegmentCount()
                    ? constraints.getSegmentVertex(Math.trunc(i / 2), i % 2)
                    : constraints.getPoint(i - 2 * constraints.getSegmentCount());
            minX = JavaMath.min(minX, point.x());
            minY = JavaMath.min(minY, point.y());
            maxX = JavaMath.max(maxX, point.x());
            maxY = JavaMath.max(maxY, point.y());
        }

        const polygonWidth: number = maxX - minX;
        const polygonHeight: number = maxY - minY;
        const usableWidth: number = model.getZoneWidth() - 1.0 - 2.0 * RenderTransform.DEFAULT_IMAGE_MARGIN;
        const usableHeight: number = model.getZoneHeight() - 1.0 - 2.0 * RenderTransform.DEFAULT_IMAGE_MARGIN;
        const scale: number =
            polygonWidth < RenderTransform.EPSILON || polygonHeight < RenderTransform.EPSILON
                ? 1.0
                : JavaMath.min(usableWidth / polygonWidth, usableHeight / polygonHeight);
        const scaledWidth: number = polygonWidth * scale;
        const scaledHeight: number = polygonHeight * scale;

        return new RenderTransform(
            minX,
            minY,
            scale,
            RenderTransform.DEFAULT_IMAGE_MARGIN + (usableWidth - scaledWidth) / 2.0,
            RenderTransform.DEFAULT_IMAGE_MARGIN + (usableHeight - scaledHeight) / 2.0,
        );
    }

    /** The same transformation, followed by a displacement to the right. */
    public movedRight(pixels: number): RenderTransform {
        return new RenderTransform(this.minX, this.minY, this.scale, this.offsetX + pixels, this.offsetY);
    }

    public projectX(x: number): number {
        return this.offsetX + (x - this.minX) * this.scale;
    }

    public projectY(y: number): number {
        return this.offsetY + (y - this.minY) * this.scale;
    }

    public getMinX(): number {
        return this.minX;
    }

    public getMinY(): number {
        return this.minY;
    }

    public getScale(): number {
        return this.scale;
    }

    public getOffsetX(): number {
        return this.offsetX;
    }

    public getOffsetY(): number {
        return this.offsetY;
    }
}
