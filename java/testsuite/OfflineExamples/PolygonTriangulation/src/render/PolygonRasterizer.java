package render;

import model.RenderTransform;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.render.raster.Rasterizer2D;

public class PolygonRasterizer
{
    /**
    The projected polygon must be new.
    */
    private static void projectPolygon(Polygon2D sourcePolygon, RenderTransform transform,
            Polygon2D projectedPolygon)
    {
        for ( int i = 0; i < sourcePolygon.getLoops().size(); ++i ) {
            // A new polygon already has its first loop
            if ( i > 0 ) {
                projectedPolygon.nextLoop();
            }
            _Polygon2DContour contour = sourcePolygon.getLoops().get(i);
            for ( int j = 0; j < contour.getVertices().size(); ++j ) {
                Vertex2D vertex = contour.getVertices().get(j);
                projectedPolygon.addVertex(transform.projectX(vertex.getX()), transform.projectY(vertex.getY()),
                    0.2, 0.6, 1.0);
            }
        }
    }

    public static void renderSmoothFilledPolygon(RGBImageUncompressed image, Polygon2D polygon,
            RenderTransform transform, RGBPixel borderColor)
    {
        Polygon2D projectedPolygon = new Polygon2D();
        projectPolygon(polygon, transform, projectedPolygon);

        try {
            Rasterizer2D.fillSmoothPolygon(image, projectedPolygon);
        }
        catch ( Exception ignored ) {
            // The border is drawn even if the polygon can not be filled
        }

        Rasterizer2D.drawPolygon(image, projectedPolygon, borderColor);
    }

    public static void renderPolygonBorder(RGBImageUncompressed image, Polygon2D polygon,
            RenderTransform transform, RGBPixel borderColor)
    {
        Polygon2D projectedPolygon = new Polygon2D();
        projectPolygon(polygon, transform, projectedPolygon);
        Rasterizer2D.drawPolygon(image, projectedPolygon, borderColor);
    }
}
