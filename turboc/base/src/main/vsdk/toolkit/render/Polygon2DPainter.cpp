#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/Polygon2DPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double Polygon2DPainter::CONTOUR_LINE_WIDTH = 2.0;
const double Polygon2DPainter::VERTEX_POINT_SIZE = 8.0;

Vector3Dd Polygon2DPainter::toSpace(double x, double y)
{
    return Vector3Dd(x, 0.0, y);
}

void Polygon2DPainter::paint(Gizmo3DDrawList* out, const Polygon2D* polygon,
                             const RendererConfiguration* quality,
                             const ColorRgb& color)
{
    if ( out == NULL || polygon == NULL || quality == NULL ) {
        return;
    }
    if ( quality->isWiresSet() ) {
        paintContours(out, polygon, color);
    }
    if ( quality->isPointsSet() ) {
        paintVertices(out, polygon, color);
    }
}

void Polygon2DPainter::paintContours(Gizmo3DDrawList* out,
                                     const Polygon2D* polygon,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygon->getLoops().size(); i++ ) {
        const _Polygon2DContour* contour = polygon->getLoops().get(i);
        if ( contour == NULL || contour->getVertices().size() < 2 ) {
            continue;
        }
        long n = contour->getVertices().size();
        for ( long j = 0; j < n; j++ ) {
            long next = (j + 1) % n;
            out->addSegment(
                toSpace(contour->getVertices().get(j).getX(), contour->getVertices().get(j).getY()),
                toSpace(contour->getVertices().get(next).getX(),
                    contour->getVertices().get(next).getY()),
                color, CONTOUR_LINE_WIDTH, 0.0);
        }
    }
}

void Polygon2DPainter::paintVertices(Gizmo3DDrawList* out,
                                     const Polygon2D* polygon,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygon->getLoops().size(); i++ ) {
        const _Polygon2DContour* contour = polygon->getLoops().get(i);
        if ( contour == NULL ) {
            continue;
        }
        for ( long j = 0; j < contour->getVertices().size(); j++ ) {
            out->addPoint(toSpace(contour->getVertices().get(j).getX(),
                contour->getVertices().get(j).getY()), color, VERTEX_POINT_SIZE, 0.0);
        }
    }
}
