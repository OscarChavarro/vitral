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

void Polygon2DPainter::paint(Gizmo3DDrawList* outRef, const Polygon2D* polygonRef,
                             const RendererConfiguration* qualityRef,
                             const ColorRgb& color)
{
    if ( outRef == NULL || polygonRef == NULL || qualityRef == NULL ) {
        return;
    }
    if ( qualityRef->isWiresSet() ) {
        paintContours(outRef, polygonRef, color);
    }
    if ( qualityRef->isPointsSet() ) {
        paintVertices(outRef, polygonRef, color);
    }
}

void Polygon2DPainter::paintContours(Gizmo3DDrawList* outRef,
                                     const Polygon2D* polygonRef,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygonRef->getLoops().size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        const _Polygon2DContour* contourRef = polygonRef->getLoops().get(i);
        if ( contourRef == NULL || contourRef->getVertices().size() < 2 ) {
            continue;
        }
        long n = contourRef->getVertices().size();
        for ( long j = 0; j < n; j++ ) {
            long next = (j + 1) % n;
            outRef->addSegment(
                toSpace(contourRef->getVertices().get(j).getX(), contourRef->getVertices().get(j).getY()),
                toSpace(contourRef->getVertices().get(next).getX(),
                    contourRef->getVertices().get(next).getY()),
                color, CONTOUR_LINE_WIDTH, 0.0);
        }
    }
}

void Polygon2DPainter::paintVertices(Gizmo3DDrawList* outRef,
                                     const Polygon2D* polygonRef,
                                     const ColorRgb& color)
{
    for ( long i = 0; i < polygonRef->getLoops().size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        const _Polygon2DContour* contourRef = polygonRef->getLoops().get(i);
        if ( contourRef == NULL ) {
            continue;
        }
        for ( long j = 0; j < contourRef->getVertices().size(); j++ ) {
            outRef->addPoint(toSpace(contourRef->getVertices().get(j).getX(),
                contourRef->getVertices().get(j).getY()), color, VERTEX_POINT_SIZE, 0.0);
        }
    }
}
