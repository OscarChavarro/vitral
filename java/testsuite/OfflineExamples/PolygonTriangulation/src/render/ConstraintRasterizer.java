package render;

import model.RenderTransform;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.render.raster.Rasterizer2D;

/**
Draws the constraints of a triangulation: the segments as lines and the points
as small squares.
*/
public class ConstraintRasterizer
{
    private static final int POINT_RADIUS = 2;

    private static void drawPoint(RGBImageUncompressed image, double x, double y,
            RenderTransform transform, RGBPixel color)
    {
        int centerX = (int)transform.projectX(x);
        int centerY = (int)transform.projectY(y);
        for ( int i = -POINT_RADIUS; i <= POINT_RADIUS; ++i ) {
            Rasterizer2D.drawLine(image, centerX - POINT_RADIUS, centerY + i, centerX + POINT_RADIUS,
                centerY + i, color);
        }
    }

    private static void drawThickLine(RGBImageUncompressed image, int x0, int y0, int x1, int y1,
            RGBPixel color)
    {
        Rasterizer2D.drawLine(image, x0, y0, x1, y1, color);
        Rasterizer2D.drawLine(image, x0 + 1, y0, x1 + 1, y1, color);
        Rasterizer2D.drawLine(image, x0, y0 + 1, x1, y1 + 1, color);
    }

    /**
    The segments and the points as they were given.
    */
    public static void renderConstraints(RGBImageUncompressed image, TriangulationConstraints constraints,
            RenderTransform transform, RGBPixel color)
    {
        for ( int i = 0; i < constraints.getSegmentCount(); ++i ) {
            Vector2Dd start = constraints.getSegmentStart(i);
            Vector2Dd end = constraints.getSegmentEnd(i);
            drawThickLine(image, (int)transform.projectX(start.x()),
                (int)transform.projectY(start.y()), (int)transform.projectX(end.x()),
                (int)transform.projectY(end.y()), color);
        }
        for ( int i = 0; i < constraints.getPointCount(); ++i ) {
            drawPoint(image, constraints.getPoint(i).x(), constraints.getPoint(i).y(), transform, color);
        }
    }

    /**
    The triangle edges on a segment, and the vertices of the points.
    */
    public static void renderConstrainedEdges(RGBImageUncompressed image, TriangulationConstraints constraints,
            PolygonTriangulation triangulation, RenderTransform transform, RGBPixel color)
    {
        for ( int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle ) {
            for ( int corner = 0; corner < 3; ++corner ) {
                if ( triangulation.getTriangleEdgeSegment(triangle, corner) < 0 ) {
                    continue;
                }
                Vector2Dd start = triangulation.getTriangleVertex(triangle, corner);
                Vector2Dd end = triangulation.getTriangleVertex(triangle, (corner + 1) % 3);
                drawThickLine(image, (int)transform.projectX(start.x()),
                    (int)transform.projectY(start.y()), (int)transform.projectX(end.x()),
                    (int)transform.projectY(end.y()), color);
            }
        }
        for ( int i = 0; i < constraints.getPointCount(); ++i ) {
            int vertex = triangulation.getPointVertexIndex(i);
            if ( vertex >= 0 ) {
                drawPoint(image, triangulation.getVertex(vertex).x(), triangulation.getVertex(vertex).y(), transform,
                    color);
            }
        }
    }
}
