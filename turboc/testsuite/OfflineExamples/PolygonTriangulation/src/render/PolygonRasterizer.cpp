#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
#include "model/RenderTransform.h"
#include "render/PolygonRasterizer.h"

/**
The projected polygon must be new.
*/
void
PolygonRasterizer::projectPolygon(const Polygon2D& sourcePolygon, const RenderTransform& transform,
    Polygon2D& projectedPolygon)
{
    for (long int i = 0; i < sourcePolygon.getLoops().size(); ++i) {
        // A new polygon already has its first loop
        if (i > 0) {
            projectedPolygon.nextLoop();
        }
        const _Polygon2DContour* contour = sourcePolygon.getLoops().get(i);
        for (long int j = 0; j < contour->getVertices().size(); ++j) {
            const Vertex2D& vertex = contour->getVertices().get(j);
            projectedPolygon.addVertex(transform.projectX(vertex.getX()), transform.projectY(vertex.getY()),
                0.2, 0.6, 1.0);
        }
    }
}

void
PolygonRasterizer::renderSmoothFilledPolygon(RGBImageUncompressed& image, const Polygon2D& polygon,
    const RenderTransform& transform, const RGBPixel& borderColor)
{
    Polygon2D projectedPolygon;
    projectPolygon(polygon, transform, projectedPolygon);

    try {
        Rasterizer2D::fillSmoothPolygon(&image, projectedPolygon);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (...) {
        // The border is drawn even if the polygon can not be filled
    }
#endif

    Rasterizer2D::drawPolygon(&image, projectedPolygon, borderColor);
}

void
PolygonRasterizer::renderPolygonBorder(RGBImageUncompressed& image, const Polygon2D& polygon,
    const RenderTransform& transform, const RGBPixel& borderColor)
{
    Polygon2D projectedPolygon;
    projectPolygon(polygon, transform, projectedPolygon);
    Rasterizer2D::drawPolygon(&image, projectedPolygon, borderColor);
}
