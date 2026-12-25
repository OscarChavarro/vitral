#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
#include "model/RenderTransform.h"
#include "render/ConstraintRasterizer.h"

void
ConstraintRasterizer::drawPoint(RGBImageUncompressed& image, double x, double y,
    const RenderTransform& transform, const RGBPixel& color)
{
    const int centerX = static_cast<int>(transform.projectX(x));
    const int centerY = static_cast<int>(transform.projectY(y));
    for (int i = -POINT_RADIUS; i <= POINT_RADIUS; ++i) {
        Rasterizer2D::drawLine(&image, centerX - POINT_RADIUS, centerY + i, centerX + POINT_RADIUS,
            centerY + i, color);
    }
}

void
ConstraintRasterizer::drawThickLine(RGBImageUncompressed& image, int x0, int y0, int x1, int y1,
    const RGBPixel& color)
{
    Rasterizer2D::drawLine(&image, x0, y0, x1, y1, color);
    Rasterizer2D::drawLine(&image, x0 + 1, y0, x1 + 1, y1, color);
    Rasterizer2D::drawLine(&image, x0, y0 + 1, x1, y1 + 1, color);
}

void
ConstraintRasterizer::renderConstraints(RGBImageUncompressed& image,
    const TriangulationConstraints& constraints, const RenderTransform& transform, const RGBPixel& color)
{
    for (int i = 0; i < constraints.getSegmentCount(); ++i) {
        const Vector2Dd& start = constraints.getSegmentStart(i);
        const Vector2Dd& end = constraints.getSegmentEnd(i);
        drawThickLine(image, static_cast<int>(transform.projectX(start.x())),
            static_cast<int>(transform.projectY(start.y())), static_cast<int>(transform.projectX(end.x())),
            static_cast<int>(transform.projectY(end.y())), color);
    }
    for (int i = 0; i < constraints.getPointCount(); ++i) {
        drawPoint(image, constraints.getPoint(i).x(), constraints.getPoint(i).y(), transform, color);
    }
}

void
ConstraintRasterizer::renderConstrainedEdges(RGBImageUncompressed& image,
    const TriangulationConstraints& constraints, const PolygonTriangulation& triangulation,
    const RenderTransform& transform, const RGBPixel& color)
{
    for (long int triangle = 0; triangle < triangulation.getTriangleCount(); ++triangle) {
        for (int corner = 0; corner < 3; ++corner) {
            if (triangulation.getTriangleEdgeSegment(triangle, corner) < 0) {
                continue;
            }
            const Vector2Dd& start = triangulation.getTriangleVertex(triangle, corner);
            const Vector2Dd& end = triangulation.getTriangleVertex(triangle, (corner + 1) % 3);
            drawThickLine(image, static_cast<int>(transform.projectX(start.x())),
                static_cast<int>(transform.projectY(start.y())), static_cast<int>(transform.projectX(end.x())),
                static_cast<int>(transform.projectY(end.y())), color);
        }
    }
    for (int i = 0; i < constraints.getPointCount(); ++i) {
        const int vertex = triangulation.getPointVertexIndex(i);
        if (vertex >= 0) {
            drawPoint(image, triangulation.getVertex(vertex).x(), triangulation.getVertex(vertex).y(), transform,
                color);
        }
    }
}
