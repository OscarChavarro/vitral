#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidProjection.h"

SketchpadSolidProjection::SketchpadSolidProjection(const SketchpadView3 &inView) : view(inView)
{
    view.getAxes(right, up, toEye);
    if ( view.isPerspective() ) {
        eye = view.getEye();
    }
}

double
SketchpadSolidProjection::getFacing(const SketchpadPolyhedron &solid, int face) const
{
    return isPerspective() ? solid.getDistance(face, eye) : solid.getNormal(face).dotProduct(toEye);
}

int
SketchpadSolidProjection::getSide(const SketchpadPolyhedron &solid, int face) const
{
    const double facing = getFacing(solid, face);
    const double limit = isPerspective() ?
        EPSILON * java::Math::max(solid.getScale(), eye.distance(solid.getPositions().get(0))) : EPSILON;
    return facing > limit ? 1 : (facing < -limit ? -1 : 0);
}

SketchpadSolidLineClass::Value
SketchpadSolidProjection::getLineClass(const SketchpadPolyhedron &solid, const SketchpadSolidEdge &edge) const
{
    const bool first = getSide(solid, edge.getFace()) > 0;
    const bool second = getSide(solid, edge.getOtherFace()) > 0;
    if ( first && second ) {
        return SketchpadSolidLineClass::VISIBLE;
    }
    return first || second ? SketchpadSolidLineClass::CONTOUR : SketchpadSolidLineClass::HIDDEN;
}

/** The view coordinates are u / w and v / w, and everything is linear along a segment */
void
SketchpadSolidProjection::getHomogeneous(const Vector3Dd &point, double &outU, double &outV, double &outW) const
{
    if ( !isPerspective() ) {
        outU = (point.dotProduct(right) - view.getCenterU()) / view.getHalfSize();
        outV = (point.dotProduct(up) - view.getCenterV()) / view.getHalfSize();
        outW = 1.0;
        return;
    }
    const Vector3Dd fromEye = point.subtract(eye);
    outU = fromEye.dotProduct(right);
    outV = fromEye.dotProduct(up);
    outW = -fromEye.dotProduct(toEye) * view.getHalfAperture();
}

bool
SketchpadSolidProjection::clip(const Vector3Dd &start, const Vector3Dd &end, double &inOutStart,
    double &inOutEnd) const
{
    double u0;
    double v0;
    double w0;
    double u1;
    double v1;
    double w1;
    getHomogeneous(start, u0, v0, w0);
    getHomogeneous(end, u1, v1, w1);
    // Each one must be positive
    const double nearest = isPerspective() ?
        SketchpadView3::NEAR_LIMIT * (1.0 + EPSILON) * view.getDistance() * view.getHalfAperture() : 0.0;
    const double atStart[5] = {w0 - u0, w0 + u0, w0 - v0, w0 + v0, w0 - nearest};
    const double atEnd[5] = {w1 - u1, w1 + u1, w1 - v1, w1 + v1, w1 - nearest};
    for ( int i = 0; i < 5; i++ ) {
        if ( atStart[i] < 0.0 && atEnd[i] < 0.0 ) {
            return false;
        }
        if ( atStart[i] >= 0.0 && atEnd[i] >= 0.0 ) {
            continue;
        }
        const double t = atStart[i] / (atStart[i] - atEnd[i]);
        if ( atStart[i] < 0.0 ) {
            inOutStart = java::Math::max(inOutStart, t);
        }
        else {
            inOutEnd = java::Math::min(inOutEnd, t);
        }
    }
    return inOutEnd > inOutStart;
}
