package render;

import model.PolygonModel;
import model.RenderTransform;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

public class TriangulationImageRenderer
{
    /**
    Draws the polygon in the left zone of the image and its triangles in the right one.
    */
    public static void render(PolygonModel model, PolygonTriangulation triangulation,
            RGBImageUncompressed image)
    {
        RGBPixel borderColor = new RGBPixel();
        borderColor.r = (byte)255;
        borderColor.g = (byte)255;
        borderColor.b = 0;
        RGBPixel constraintColor = new RGBPixel();
        constraintColor.r = 0;
        constraintColor.g = 0;
        constraintColor.b = 0;
        RenderTransform leftZone = RenderTransform.compute(model.getPolygon2D(), model);
        RenderTransform rightZone = leftZone.movedRight(model.getZoneWidth());

        image.init(model.getImageWidth(), model.getImageHeight());
        image.createTestPattern();
        PolygonRasterizer.renderSmoothFilledPolygon(image, model.getPolygon2D(), leftZone, borderColor);
        TriangleRasterizer.renderTriangulatedPolygon(image, model.getPolygon2D(), triangulation,
            rightZone, borderColor);
        ConstraintRasterizer.renderConstraints(image, model.getConstraints(), leftZone, constraintColor);
        ConstraintRasterizer.renderConstrainedEdges(image, model.getConstraints(), triangulation, rightZone,
            constraintColor);
    }
}
