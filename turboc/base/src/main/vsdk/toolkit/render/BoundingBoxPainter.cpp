#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/SelectionCorners.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb BoundingBoxPainter::EDGES_COLOR(1, 1, 0);

void BoundingBoxPainter::paintEdges(GizmoPrimitiveSink* outRef,
                                    const double* minmaxRef)
{
    paintEdges(outRef, minmaxRef, EDGES_COLOR, 0.0);
}

void BoundingBoxPainter::paintEdges(GizmoPrimitiveSink* outRef,
                                    const double* minmaxRef,
                                    const ColorRgb& color, double depthBias)
{
    if ( outRef == NULL || minmaxRef == NULL ) {
        return;
    }
    double x0 = minmaxRef[0];
    double y0 = minmaxRef[1];
    double z0 = minmaxRef[2];
    double x1 = minmaxRef[3];
    double y1 = minmaxRef[4];
    double z1 = minmaxRef[5];

    addEdge(outRef, color, depthBias, x0, y0, z0, x1, y0, z0);
    addEdge(outRef, color, depthBias, x0, y0, z1, x1, y0, z1);
    addEdge(outRef, color, depthBias, x0, y1, z0, x1, y1, z0);
    addEdge(outRef, color, depthBias, x0, y1, z1, x1, y1, z1);

    addEdge(outRef, color, depthBias, x0, y0, z0, x0, y1, z0);
    addEdge(outRef, color, depthBias, x1, y0, z0, x1, y1, z0);
    addEdge(outRef, color, depthBias, x0, y0, z1, x0, y1, z1);
    addEdge(outRef, color, depthBias, x1, y0, z1, x1, y1, z1);

    addEdge(outRef, color, depthBias, x0, y0, z0, x0, y0, z1);
    addEdge(outRef, color, depthBias, x1, y0, z0, x1, y0, z1);
    addEdge(outRef, color, depthBias, x0, y1, z0, x0, y1, z1);
    addEdge(outRef, color, depthBias, x1, y1, z0, x1, y1, z1);
}

void BoundingBoxPainter::addEdge(GizmoPrimitiveSink* outRef,
                                 const ColorRgb& color, double depthBias,
                                 double ax, double ay, double az, double bx,
                                 double by, double bz)
{
    outRef->addSegment(Vector3Dd(ax, ay, az), Vector3Dd(bx, by, bz),
        color, 1.0, depthBias);
}

void BoundingBoxPainter::paintSelectionCorners(GizmoPrimitiveSink* outRef,
                                               const double* minmaxRef)
{
    paintSelectionCorners(outRef, minmaxRef, 0.0);
}

void BoundingBoxPainter::paintSelectionCorners(GizmoPrimitiveSink* outRef,
                                               const double* minmaxRef,
                                               double depthBias)
{
    if ( outRef == NULL ) {
        return;
    }
    ArrayList<Vector3Dd> segments =
        SelectionCorners::buildSegments(minmaxRef);
    ColorRgb c = SelectionCorners::getDefaultColor();

    for ( long i = 0; i + 1 < segments.size(); i += 2 ) {
        outRef->addSegment(segments.get(i), segments.get(i + 1), c, 1.0,
            depthBias);
    }
}
