#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "model/PolygonTriangulationQuality.h"

PolygonTriangulationQuality::PolygonTriangulationQuality(double areaVariation, double minimumAngle,
    double maximumAngle, double minimumRegularity, double meanRegularity)
    : areaVariation(areaVariation)
    , minimumAngle(minimumAngle)
    , maximumAngle(maximumAngle)
    , minimumRegularity(minimumRegularity)
    , meanRegularity(meanRegularity)
{
}

static double
angleAt(const Vector2Dd& apex, const Vector2Dd& a, const Vector2Dd& b)
{
    const Vector2Dd u = a.subtract(apex);
    const Vector2Dd v = b.subtract(apex);
    return java::Math::toDegrees(std::atan2(java::Math::abs(u.x() * v.y() - u.y() * v.x()), u.x() * v.x() + u.y() * v.y()));
}

PolygonTriangulationQuality
PolygonTriangulationQuality::measure(const PolygonTriangulation& triangulation)
{
    const long int triangleCount = triangulation.getTriangleCount();
    if (triangleCount == 0) {
        return PolygonTriangulationQuality(0.0, 0.0, 0.0, 0.0, 0.0);
    }

    double areaSum = 0.0;
    double squaredAreaSum = 0.0;
    double minimumAngle = 180.0;
    double maximumAngle = 0.0;
    double minimumRegularity = 1.0;
    double regularitySum = 0.0;

    for (long int triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex) {
        const double area = triangulation.computeSignedArea(triangleIndex);
        areaSum += area;
        squaredAreaSum += area * area;

        double squaredEdgeSum = 0.0;
        for (int corner = 0; corner < 3; ++corner) {
            const Vector2Dd& apex = triangulation.getTriangleVertex(triangleIndex, corner);
            const Vector2Dd& a = triangulation.getTriangleVertex(triangleIndex, (corner + 1) % 3);
            const Vector2Dd& b = triangulation.getTriangleVertex(triangleIndex, (corner + 2) % 3);
            const double angle = angleAt(apex, a, b);
            minimumAngle = java::Math::min(minimumAngle, angle);
            maximumAngle = java::Math::max(maximumAngle, angle);
            squaredEdgeSum += a.subtract(b).lengthSquared();
        }
        const double regularity = 4.0 * java::Math::sqrt(3.0) * area / squaredEdgeSum;
        minimumRegularity = java::Math::min(minimumRegularity, regularity);
        regularitySum += regularity;
    }

    const double count = static_cast<double>(triangleCount);
    const double meanArea = areaSum / count;
    const double variance = java::Math::max(0.0, squaredAreaSum / count - meanArea * meanArea);
    return PolygonTriangulationQuality(java::Math::sqrt(variance) / meanArea, minimumAngle, maximumAngle,
        minimumRegularity, regularitySum / count);
}

double
PolygonTriangulationQuality::getAreaVariation() const
{
    return areaVariation;
}

double
PolygonTriangulationQuality::getMinimumAngle() const
{
    return minimumAngle;
}

double
PolygonTriangulationQuality::getMaximumAngle() const
{
    return maximumAngle;
}

double
PolygonTriangulationQuality::getMinimumRegularity() const
{
    return minimumRegularity;
}

double
PolygonTriangulationQuality::getMeanRegularity() const
{
    return meanRegularity;
}
