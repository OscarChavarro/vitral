package model;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;

/**
Immutable measurements of the shape of the triangles. All of them are zero when
there are no triangles.
*/
public class PolygonTriangulationQuality
{
    private final double areaVariation;
    private final double minimumAngle;
    private final double maximumAngle;
    private final double minimumRegularity;
    private final double meanRegularity;

    public PolygonTriangulationQuality(double areaVariation, double minimumAngle,
            double maximumAngle, double minimumRegularity, double meanRegularity)
    {
        this.areaVariation = areaVariation;
        this.minimumAngle = minimumAngle;
        this.maximumAngle = maximumAngle;
        this.minimumRegularity = minimumRegularity;
        this.meanRegularity = meanRegularity;
    }

    private static double angleAt(Vector2Dd apex, Vector2Dd a, Vector2Dd b)
    {
        Vector2Dd u = a.subtract(apex);
        Vector2Dd v = b.subtract(apex);
        return Math.toDegrees(Math.atan2(Math.abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()));
    }

    public static PolygonTriangulationQuality measure(PolygonTriangulation triangulation)
    {
        int triangleCount = triangulation.getTriangleCount();
        if ( triangleCount == 0 ) {
            return new PolygonTriangulationQuality(0.0, 0.0, 0.0, 0.0, 0.0);
        }

        double areaSum = 0.0;
        double squaredAreaSum = 0.0;
        double minimumAngle = 180.0;
        double maximumAngle = 0.0;
        double minimumRegularity = 1.0;
        double regularitySum = 0.0;

        for ( int triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex ) {
            double area = triangulation.computeSignedArea(triangleIndex);
            areaSum += area;
            squaredAreaSum += area * area;

            double squaredEdgeSum = 0.0;
            for ( int corner = 0; corner < 3; ++corner ) {
                Vector2Dd apex = triangulation.getTriangleVertex(triangleIndex, corner);
                Vector2Dd a = triangulation.getTriangleVertex(triangleIndex, (corner + 1) % 3);
                Vector2Dd b = triangulation.getTriangleVertex(triangleIndex, (corner + 2) % 3);
                double angle = angleAt(apex, a, b);
                minimumAngle = Math.min(minimumAngle, angle);
                maximumAngle = Math.max(maximumAngle, angle);
                squaredEdgeSum += a.subtract(b).lengthSquared();
            }
            double regularity = 4.0 * Math.sqrt(3.0) * area / squaredEdgeSum;
            minimumRegularity = Math.min(minimumRegularity, regularity);
            regularitySum += regularity;
        }

        double count = (double)triangleCount;
        double meanArea = areaSum / count;
        double variance = Math.max(0.0, squaredAreaSum / count - meanArea * meanArea);
        return new PolygonTriangulationQuality(Math.sqrt(variance) / meanArea, minimumAngle, maximumAngle,
            minimumRegularity, regularitySum / count);
    }

    /**
    Standard deviation of the areas over their mean: zero if all of them are equal.
    */
    public double getAreaVariation()
    {
        return areaVariation;
    }

    /**
    Degrees.
    */
    public double getMinimumAngle()
    {
        return minimumAngle;
    }

    public double getMaximumAngle()
    {
        return maximumAngle;
    }

    /**
    Regularity of a triangle: 4 sqrt(3) area / (sum of squared edges). It is 1 for
    an equilateral triangle and 0 for a degenerate one.
    */
    public double getMinimumRegularity()
    {
        return minimumRegularity;
    }

    public double getMeanRegularity()
    {
        return meanRegularity;
    }
}
