#include <cmath>

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

SketchpadView3::SketchpadView3(Kind inKind)
    : kind(inKind), centerU(0.0), centerV(0.0), halfSize(SketchpadUnits::DEFAULT_SCOPE_HALF_SIZE), target(0, 0, 0),
      azimuth(-1.0), elevation(0.45), distance(12.0), halfAperture(0.3)
{
}

const char *
SketchpadView3::getName() const
{
    static const char *const NAMES[] = {"top", "front", "side", "perspective"};
    return NAMES[kind];
}

void
SketchpadView3::getAxes(Vector3Dd &outRight, Vector3Dd &outUp, Vector3Dd &outToEye) const
{
    switch ( kind ) {
      case TOP:
        outRight = Vector3Dd(1, 0, 0);
        outUp = Vector3Dd(0, 1, 0);
        outToEye = Vector3Dd(0, 0, 1);
        break;
      case FRONT:
        outRight = Vector3Dd(1, 0, 0);
        outUp = Vector3Dd(0, 0, 1);
        outToEye = Vector3Dd(0, -1, 0);
        break;
      case SIDE:
        outRight = Vector3Dd(0, 1, 0);
        outUp = Vector3Dd(0, 0, 1);
        outToEye = Vector3Dd(1, 0, 0);
        break;
      default:
        outToEye = Vector3Dd(std::cos(elevation) * std::cos(azimuth), std::cos(elevation) * std::sin(azimuth),
            std::sin(elevation));
        outRight = Vector3Dd(-std::sin(azimuth), std::cos(azimuth), 0);
        outUp = outToEye.crossProduct(outRight);
        break;
    }
}

Vector3Dd
SketchpadView3::getEye() const
{
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    getAxes(right, up, toEye);
    return target.add(toEye.multiply(distance));
}

bool
SketchpadView3::project(const Vector3Dd &point, double &outU, double &outV, double &outDepth) const
{
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    getAxes(right, up, toEye);
    if ( !isPerspective() ) {
        outU = (point.dotProduct(right) - centerU) / halfSize;
        outV = (point.dotProduct(up) - centerV) / halfSize;
        outDepth = -point.dotProduct(toEye);
        return true;
    }
    const Vector3Dd fromEye = point.subtract(target.add(toEye.multiply(distance)));
    outDepth = -fromEye.dotProduct(toEye);
    if ( outDepth < NEAR_LIMIT * distance ) {
        return false;
    }
    outU = fromEye.dotProduct(right) / (outDepth * halfAperture);
    outV = fromEye.dotProduct(up) / (outDepth * halfAperture);
    return true;
}

void
SketchpadView3::getRay(double u, double v, Vector3Dd &outOrigin, Vector3Dd &outDirection) const
{
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    getAxes(right, up, toEye);
    if ( !isPerspective() ) {
        outOrigin = right.multiply(centerU + u * halfSize).add(up.multiply(centerV + v * halfSize));
        outDirection = toEye.multiply(-1.0);
        return;
    }
    outOrigin = getEye();
    outDirection = right.multiply(u * halfAperture).add(up.multiply(v * halfAperture)).subtract(toEye);
    outDirection = outDirection.multiply(1.0 / outDirection.length());
}

Vector3Dd
SketchpadView3::unproject(double u, double v, double depth) const
{
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    getAxes(right, up, toEye);
    if ( !isPerspective() ) {
        return right.multiply(centerU + u * halfSize).add(up.multiply(centerV + v * halfSize)).subtract(
            toEye.multiply(depth));
    }
    const double scale = halfAperture * depth;
    return getEye().add(right.multiply(u * scale)).add(up.multiply(v * scale)).subtract(toEye.multiply(depth));
}
