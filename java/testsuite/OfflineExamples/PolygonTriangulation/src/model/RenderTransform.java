package model;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

/**
Immutable transformation from the coordinates of the polygon to the pixels of
the image.
*/
public class RenderTransform
{
    private static final double EPSILON = 1e-9;
    private static final int DEFAULT_IMAGE_MARGIN = 10;

    private final double minX;
    private final double minY;
    private final double scale;
    private final double offsetX;
    private final double offsetY;

    public RenderTransform(double minX, double minY, double scale,
            double offsetX, double offsetY)
    {
        this.minX = minX;
        this.minY = minY;
        this.scale = scale;
        this.offsetX = offsetX;
        this.offsetY = offsetY;
    }

    /**
    Centers the polygon and its constraints in the left zone of the image.
    */
    public static RenderTransform compute(Polygon2D polygon, PolygonModel model)
    {
        double minX = Double.MAX_VALUE;
        double minY = Double.MAX_VALUE;
        double maxX = -Double.MAX_VALUE;
        double maxY = -Double.MAX_VALUE;

        for ( int i = 0; i < polygon.getLoops().size(); ++i ) {
            _Polygon2DContour contour = polygon.getLoops().get(i);
            for ( int j = 0; j < contour.getVertices().size(); ++j ) {
                Vertex2D vertex = contour.getVertices().get(j);
                minX = Math.min(minX, vertex.getX());
                minY = Math.min(minY, vertex.getY());
                maxX = Math.max(maxX, vertex.getX());
                maxY = Math.max(maxY, vertex.getY());
            }
        }
        TriangulationConstraints constraints = model.getConstraints();
        for ( int i = 0; i < 2 * constraints.getSegmentCount() + constraints.getPointCount(); ++i ) {
            Vector2Dd point = i < 2 * constraints.getSegmentCount() ?
                constraints.getSegmentVertex(i / 2, i % 2) :
                constraints.getPoint(i - 2 * constraints.getSegmentCount());
            minX = Math.min(minX, point.x());
            minY = Math.min(minY, point.y());
            maxX = Math.max(maxX, point.x());
            maxY = Math.max(maxY, point.y());
        }

        double polygonWidth = maxX - minX;
        double polygonHeight = maxY - minY;
        double usableWidth = model.getZoneWidth() - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
        double usableHeight = model.getZoneHeight() - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
        double scale = (polygonWidth < EPSILON || polygonHeight < EPSILON) ? 1.0
            : Math.min(usableWidth / polygonWidth, usableHeight / polygonHeight);
        double scaledWidth = polygonWidth * scale;
        double scaledHeight = polygonHeight * scale;

        return new RenderTransform(minX, minY, scale,
            DEFAULT_IMAGE_MARGIN + (usableWidth - scaledWidth) / 2.0,
            DEFAULT_IMAGE_MARGIN + (usableHeight - scaledHeight) / 2.0);
    }

    /**
    The same transformation, followed by a displacement to the right.
    */
    public RenderTransform movedRight(int pixels)
    {
        return new RenderTransform(minX, minY, scale, offsetX + pixels, offsetY);
    }

    public double projectX(double x)
    {
        return offsetX + (x - minX) * scale;
    }

    public double projectY(double y)
    {
        return offsetY + (y - minY) * scale;
    }

    public double getMinX()
    {
        return minX;
    }

    public double getMinY()
    {
        return minY;
    }

    public double getScale()
    {
        return scale;
    }

    public double getOffsetX()
    {
        return offsetX;
    }

    public double getOffsetY()
    {
        return offsetY;
    }
}
