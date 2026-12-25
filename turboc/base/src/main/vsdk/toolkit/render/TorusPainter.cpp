#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/TorusPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb TorusPainter::POINT_COLOR(1, 0, 0);
const ColorRgb TorusPainter::WIRE_COLOR(1, 1, 1);
const ColorRgb TorusPainter::NORMAL_COLOR(1, 1, 0);
const double TorusPainter::NORMAL_LENGTH = 0.1;
const double TorusPainter::POINT_SIZE = 1.0;
const double TorusPainter::LINE_WIDTH = 1.0;

Vector3Dd TorusPainter::pointAt(const Torus* torusRef, int i, int j,
                                int majorSegments, int minorSegments)
{
    return GeometryTessellator::torusPoint(torusRef->getMajorRadius(),
        torusRef->getMinorRadius(), 2 * Math::PI * i / majorSegments,
        2 * Math::PI * j / minorSegments);
}

void TorusPainter::paintPoints(Gizmo3DDrawList* outRef, const Torus* torusRef,
                               int majorSegments, int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        for ( int j = 0; j < minorSegments; j++ ) {
            outRef->addPoint(pointAt(torusRef, i, j, majorSegments, minorSegments),
                POINT_COLOR, POINT_SIZE, 0.0);
        }
    }
}

void TorusPainter::paintWires(GizmoPrimitiveSink* outRef, const Torus* torusRef,
                              int majorSegments, int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        for ( int j = 0; j < minorSegments; j++ ) {
            Vector3Dd p = pointAt(torusRef, i, j, majorSegments, minorSegments);
            outRef->addSegment(p,
                pointAt(torusRef, i, j + 1, majorSegments, minorSegments),
                WIRE_COLOR, LINE_WIDTH, 0.0);
            outRef->addSegment(p,
                pointAt(torusRef, i + 1, j, majorSegments, minorSegments),
                WIRE_COLOR, LINE_WIDTH, 0.0);
        }
    }
}

void TorusPainter::paintVertexNormals(GizmoPrimitiveSink* outRef,
                                      const Torus* torusRef, int majorSegments,
                                      int minorSegments)
{
    for ( int i = 0; i < majorSegments; i++ ) {
        double w = 2 * Math::PI * i / majorSegments;
        for ( int j = 0; j < minorSegments; j++ ) {
            double v = 2 * Math::PI * j / minorSegments;
            Vector3Dd p = pointAt(torusRef, i, j, majorSegments, minorSegments);
            Vector3Dd n = GeometryTessellator::torusNormal(w, v);
            outRef->addSegment(p, p.add(n.multiply(NORMAL_LENGTH)),
                NORMAL_COLOR, LINE_WIDTH, 0.0);
        }
    }
}
