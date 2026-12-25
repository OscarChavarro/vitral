package render;

import model.RenderTransform;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.render.raster.Rasterizer2D;

public class TriangleRasterizer
{
    private static final int PALETTE_SIZE = 8;
    private static final byte[][] TRIANGLE_FILL_PALETTE = {
        {(byte)210, (byte)90,  (byte)90},
        {(byte)90,  (byte)200, (byte)90},
        {(byte)90,  (byte)90,  (byte)220},
        {(byte)210, (byte)200, (byte)80},
        {(byte)80,  (byte)200, (byte)200},
        {(byte)200, (byte)80,  (byte)200},
        {(byte)200, (byte)140, (byte)60},
        {(byte)140, (byte)80,  (byte)200},
    };

    private static RGBPixel fillColorOf(int triangleIndex)
    {
        byte[] entry = TRIANGLE_FILL_PALETTE[triangleIndex % PALETTE_SIZE];
        RGBPixel color = new RGBPixel();
        color.r = entry[0];
        color.g = entry[1];
        color.b = entry[2];
        return color;
    }

    private static void fillTriangle(RGBImageUncompressed image,
            int x0, int y0, int x1, int y1, int x2, int y2, RGBPixel color)
    {
        int yMin = Math.max(0, Math.min(y0, Math.min(y1, y2)));
        int yMax = Math.min(image.getYSize() - 1, Math.max(y0, Math.max(y1, y2)));
        int[][] vertices = {{x0, y0}, {x1, y1}, {x2, y2}};

        for ( int y = yMin; y <= yMax; ++y ) {
            int xMin = Integer.MAX_VALUE;
            int xMax = Integer.MIN_VALUE;

            for ( int edgeIndex = 0; edgeIndex < 3; ++edgeIndex ) {
                int ax = vertices[edgeIndex][0];
                int ay = vertices[edgeIndex][1];
                int bx = vertices[(edgeIndex + 1) % 3][0];
                int by = vertices[(edgeIndex + 1) % 3][1];

                if ( ay == by ) {
                    if ( ay == y ) {
                        xMin = Math.min(xMin, Math.min(ax, bx));
                        xMax = Math.max(xMax, Math.max(ax, bx));
                    }
                }
                else if ( (ay <= y && y <= by) || (by <= y && y <= ay) ) {
                    double interpolationFactor = (double)(y - ay) / (double)(by - ay);
                    int xIntersection = (int)(ax + interpolationFactor * (bx - ax));
                    xMin = Math.min(xMin, xIntersection);
                    xMax = Math.max(xMax, xIntersection);
                }
            }

            if ( xMin > xMax ) {
                continue;
            }

            xMin = Math.max(0, xMin);
            xMax = Math.min(image.getXSize() - 1, xMax);

            for ( int x = xMin; x <= xMax; ++x ) {
                image.putPixelRgb(x, y, color);
            }
        }
    }

    public static void renderTriangulatedPolygon(RGBImageUncompressed image, Polygon2D polygon,
            PolygonTriangulation triangulation, RenderTransform transform, RGBPixel borderColor)
    {
        RGBPixel edgeColor = new RGBPixel();
        edgeColor.r = (byte)255;
        edgeColor.g = (byte)255;
        edgeColor.b = (byte)255;

        for ( int i = 0; i < triangulation.getTriangleCount(); ++i ) {
            Vector2Dd vertexA = triangulation.getTriangleVertex(i, 0);
            Vector2Dd vertexB = triangulation.getTriangleVertex(i, 1);
            Vector2Dd vertexC = triangulation.getTriangleVertex(i, 2);

            int ax = (int)transform.projectX(vertexA.x());
            int ay = (int)transform.projectY(vertexA.y());
            int bx = (int)transform.projectX(vertexB.x());
            int by = (int)transform.projectY(vertexB.y());
            int cx = (int)transform.projectX(vertexC.x());
            int cy = (int)transform.projectY(vertexC.y());

            RGBPixel fillColor = fillColorOf(i);
            fillTriangle(image, ax, ay, bx, by, cx, cy, fillColor);
            Rasterizer2D.drawLine(image, ax, ay, bx, by, edgeColor);
            Rasterizer2D.drawLine(image, bx, by, cx, cy, edgeColor);
            Rasterizer2D.drawLine(image, cx, cy, ax, ay, edgeColor);
        }

        PolygonRasterizer.renderPolygonBorder(image, polygon, transform, borderColor);
    }
}
