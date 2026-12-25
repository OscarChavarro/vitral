#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "model/PolygonModel.h"
#include "model/RenderTransform.h"

const double RenderTransform::EPSILON = 1e-9;

RenderTransform::RenderTransform(double x, double y, double factor, double xOffset, double yOffset)
    : minX(x)
    , minY(y)
    , scale(factor)
    , offsetX(xOffset)
    , offsetY(yOffset)
{
}

RenderTransform
RenderTransform::compute(const Polygon2D& polygon, const PolygonModel& model)
{
    double minX = Double::MAX_VALUE;
    double minY = Double::MAX_VALUE;
    double maxX = -Double::MAX_VALUE;
    double maxY = -Double::MAX_VALUE;

    for (long int i = 0; i < polygon.getLoops().size(); ++i) {
        const _Polygon2DContour* contour = polygon.getLoops().get(i);
        for (long int j = 0; j < contour->getVertices().size(); ++j) {
            const Vertex2D& vertex = contour->getVertices().get(j);
            minX = Math::min(minX, vertex.getX());
            minY = Math::min(minY, vertex.getY());
            maxX = Math::max(maxX, vertex.getX());
            maxY = Math::max(maxY, vertex.getY());
        }
    }
    const TriangulationConstraints& constraints = model.getConstraints();
    for (int k = 0; k < 2 * constraints.getSegmentCount() + constraints.getPointCount(); ++k) {
        const Vector2Dd& point = k < 2 * constraints.getSegmentCount() ?
            constraints.getSegmentVertex(k / 2, k % 2) :
            constraints.getPoint(k - 2 * constraints.getSegmentCount());
        minX = Math::min(minX, point.x());
        minY = Math::min(minY, point.y());
        maxX = Math::max(maxX, point.x());
        maxY = Math::max(maxY, point.y());
    }

    const double polygonWidth = maxX - minX;
    const double polygonHeight = maxY - minY;
    const double usableWidth = model.getZoneWidth() - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
    const double usableHeight = model.getZoneHeight() - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
    const double scale =
        (polygonWidth < EPSILON || polygonHeight < EPSILON) ? 1.0 :
        Math::min(usableWidth / polygonWidth, usableHeight / polygonHeight);
    const double scaledWidth = polygonWidth * scale;
    const double scaledHeight = polygonHeight * scale;

    return RenderTransform(minX, minY, scale,
        DEFAULT_IMAGE_MARGIN + (usableWidth - scaledWidth) / 2.0,
        DEFAULT_IMAGE_MARGIN + (usableHeight - scaledHeight) / 2.0);
}

RenderTransform
RenderTransform::movedRight(int pixels) const
{
    return RenderTransform(minX, minY, scale, offsetX + pixels, offsetY);
}

double
RenderTransform::projectX(double x) const
{
    return offsetX + (x - minX) * scale;
}

double
RenderTransform::projectY(double y) const
{
    return offsetY + (y - minY) * scale;
}

double
RenderTransform::getMinX() const
{
    return minX;
}

double
RenderTransform::getMinY() const
{
    return minY;
}

double
RenderTransform::getScale() const
{
    return scale;
}

double
RenderTransform::getOffsetX() const
{
    return offsetX;
}

double
RenderTransform::getOffsetY() const
{
    return offsetY;
}
