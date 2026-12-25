// VSDK classes
import { Polygon2D, type RGBImageUncompressed, type RGBPixel, Rasterizer2D } from "@vitral/base";

// Application classes
import type { RenderTransform } from "../model/RenderTransform.js";

export class PolygonRasterizer {
    /**
    The projected polygon must be new.
    */
    private static projectPolygon(
        sourcePolygon: Polygon2D,
        transform: RenderTransform,
        projectedPolygon: Polygon2D,
    ): void {
        for (let i = 0; i < sourcePolygon.getLoops().length; ++i) {
            // A new polygon already has its first loop
            if (i > 0) {
                projectedPolygon.nextLoop();
            }
            for (const vertex of sourcePolygon.getLoops()[i]!.getVertices()) {
                projectedPolygon.addVertex(
                    transform.projectX(vertex.getX()),
                    transform.projectY(vertex.getY()),
                    0.2,
                    0.6,
                    1.0,
                );
            }
        }
    }

    public static renderSmoothFilledPolygon(
        image: RGBImageUncompressed,
        polygon: Polygon2D,
        transform: RenderTransform,
        borderColor: RGBPixel,
    ): void {
        const projectedPolygon: Polygon2D = new Polygon2D();
        PolygonRasterizer.projectPolygon(polygon, transform, projectedPolygon);

        try {
            Rasterizer2D.fillSmoothPolygon(image, projectedPolygon);
        } catch {
            // The border is drawn even if the polygon can not be filled
        }

        Rasterizer2D.drawPolygon(image, projectedPolygon, borderColor);
    }

    public static renderPolygonBorder(
        image: RGBImageUncompressed,
        polygon: Polygon2D,
        transform: RenderTransform,
        borderColor: RGBPixel,
    ): void {
        const projectedPolygon: Polygon2D = new Polygon2D();
        PolygonRasterizer.projectPolygon(polygon, transform, projectedPolygon);
        Rasterizer2D.drawPolygon(image, projectedPolygon, borderColor);
    }
}
