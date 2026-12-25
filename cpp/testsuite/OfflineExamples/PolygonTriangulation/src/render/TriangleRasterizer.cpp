#include <climits>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
#include "model/RenderTransform.h"
#include "render/PolygonRasterizer.h"
#include "render/TriangleRasterizer.h"

const unsigned char TriangleRasterizer::TRIANGLE_FILL_PALETTE[PALETTE_SIZE][3] = {
    {210, 90, 90},
    {90, 200, 90},
    {90, 90, 220},
    {210, 200, 80},
    {80, 200, 200},
    {200, 80, 200},
    {200, 140, 60},
    {140, 80, 200},
};

RGBPixel
TriangleRasterizer::fillColorOf(long int triangleIndex)
{
    const unsigned char* entry = TRIANGLE_FILL_PALETTE[triangleIndex % PALETTE_SIZE];
    return RGBPixel(static_cast<char>(entry[0]), static_cast<char>(entry[1]), static_cast<char>(entry[2]));
}

void
TriangleRasterizer::fillTriangle(RGBImageUncompressed& image, int x0, int y0, int x1, int y1,
    int x2, int y2, RGBPixel& color)
{
    const int yMin = java::Math::max(0, java::Math::min(y0, java::Math::min(y1, y2)));
    const int yMax = java::Math::min(image.getYSize() - 1, java::Math::max(y0, java::Math::max(y1, y2)));
    const int vertices[3][2] = {{x0, y0}, {x1, y1}, {x2, y2}};

    for (int y = yMin; y <= yMax; ++y) {
        int xMin = INT_MAX;
        int xMax = INT_MIN;

        for (int edgeIndex = 0; edgeIndex < 3; ++edgeIndex) {
            const int ax = vertices[edgeIndex][0];
            const int ay = vertices[edgeIndex][1];
            const int bx = vertices[(edgeIndex + 1) % 3][0];
            const int by = vertices[(edgeIndex + 1) % 3][1];

            if (ay == by) {
                if (ay == y) {
                    xMin = java::Math::min(xMin, java::Math::min(ax, bx));
                    xMax = java::Math::max(xMax, java::Math::max(ax, bx));
                }
            }
            else if ((ay <= y && y <= by) || (by <= y && y <= ay)) {
                const double interpolationFactor =
                    static_cast<double>(y - ay) / static_cast<double>(by - ay);
                const int xIntersection = static_cast<int>(
                    ax + interpolationFactor * (bx - ax));
                xMin = java::Math::min(xMin, xIntersection);
                xMax = java::Math::max(xMax, xIntersection);
            }
        }

        if (xMin > xMax) {
            continue;
        }

        xMin = java::Math::max(0, xMin);
        xMax = java::Math::min(image.getXSize() - 1, xMax);

        for (int x = xMin; x <= xMax; ++x) {
            image.putPixelRgb(x, y, &color);
        }
    }
}

void
TriangleRasterizer::renderTriangulatedPolygon(RGBImageUncompressed& image, const Polygon2D& polygon,
    const PolygonTriangulation& triangulation, const RenderTransform& transform,
    const RGBPixel& borderColor)
{
    const RGBPixel edgeColor(static_cast<char>(255), static_cast<char>(255), static_cast<char>(255));

    for (long int i = 0; i < triangulation.getTriangleCount(); ++i) {
        const Vector2Dd& vertexA = triangulation.getTriangleVertex(i, 0);
        const Vector2Dd& vertexB = triangulation.getTriangleVertex(i, 1);
        const Vector2Dd& vertexC = triangulation.getTriangleVertex(i, 2);

        const int ax = static_cast<int>(transform.projectX(vertexA.x()));
        const int ay = static_cast<int>(transform.projectY(vertexA.y()));
        const int bx = static_cast<int>(transform.projectX(vertexB.x()));
        const int by = static_cast<int>(transform.projectY(vertexB.y()));
        const int cx = static_cast<int>(transform.projectX(vertexC.x()));
        const int cy = static_cast<int>(transform.projectY(vertexC.y()));

        RGBPixel fillColor = fillColorOf(i);
        fillTriangle(image, ax, ay, bx, by, cx, cy, fillColor);
        Rasterizer2D::drawLine(&image, ax, ay, bx, by, edgeColor);
        Rasterizer2D::drawLine(&image, bx, by, cx, cy, edgeColor);
        Rasterizer2D::drawLine(&image, cx, cy, ax, ay, edgeColor);
    }

    PolygonRasterizer::renderPolygonBorder(image, polygon, transform, borderColor);
}
