// VSDK classes
import { type PolygonTriangulation, type RGBImageUncompressed, RGBPixel, VSDK } from "@vitral/base";

// Application classes
import type { PolygonModel } from "../model/PolygonModel.js";
import { RenderTransform } from "../model/RenderTransform.js";
import { ConstraintRasterizer } from "./ConstraintRasterizer.js";
import { PolygonRasterizer } from "./PolygonRasterizer.js";
import { TriangleRasterizer } from "./TriangleRasterizer.js";

export class TriangulationImageRenderer {
    /** Draws the polygon in the left zone of the image and its triangles in the right one. */
    public static render(model: PolygonModel, triangulation: PolygonTriangulation, image: RGBImageUncompressed): void {
        const borderColor: RGBPixel = new RGBPixel();
        borderColor.r = VSDK.unsigned8BitInteger2signedByte(255);
        borderColor.g = VSDK.unsigned8BitInteger2signedByte(255);
        borderColor.b = 0;
        const constraintColor: RGBPixel = new RGBPixel();
        constraintColor.r = 0;
        constraintColor.g = 0;
        constraintColor.b = 0;
        const leftZone: RenderTransform = RenderTransform.compute(model.getPolygon2D(), model);
        const rightZone: RenderTransform = leftZone.movedRight(model.getZoneWidth());

        image.init(model.getImageWidth(), model.getImageHeight());
        image.createTestPattern();
        PolygonRasterizer.renderSmoothFilledPolygon(image, model.getPolygon2D(), leftZone, borderColor);
        TriangleRasterizer.renderTriangulatedPolygon(
            image,
            model.getPolygon2D(),
            triangulation,
            rightZone,
            borderColor,
        );
        ConstraintRasterizer.renderConstraints(image, model.getConstraints(), leftZone, constraintColor);
        ConstraintRasterizer.renderConstrainedEdges(
            image,
            model.getConstraints(),
            triangulation,
            rightZone,
            constraintColor,
        );
    }
}
