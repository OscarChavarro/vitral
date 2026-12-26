#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelFrame.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadPolyhedron.h"

SketchpadAppelFrame::SketchpadAppelFrame(const SketchpadView3 &inView,
    const java::ArrayList<SketchpadPolyhedron> &solids)
    : view(inView), nearest(0.0), depthRange(1.0)
{
    view.getAxes(right, up, toEye);
    if ( view.isPerspective() ) {
        eye = view.getEye();
        return;
    }
    double low = java::Double::MAX_VALUE;
    double high = -java::Double::MAX_VALUE;
    for ( long i = 0; i < solids.size(); i++ ) {
        for ( long j = 0; j < solids.get(i).getPositions().size(); j++ ) {
            const double depth = -solids.get(i).getPositions().get(j).dotProduct(toEye);
            low = java::Math::min(low, depth);
            high = java::Math::max(high, depth);
        }
    }
    if ( low <= high ) {
        nearest = low;
        depthRange = java::Math::max(high - low, view.getHalfSize());
    }
}

SketchpadView3
SketchpadAppelFrame::getView() const
{
    SketchpadView3 result(SketchpadView3::PERSPECTIVE);
    result.setOrientation(0.0, 0.0);
    result.setDistance(DISTANCE);
    result.setTarget(Vector3Dd(-DISTANCE, 0, 0));
    if ( view.isPerspective() ) {
        result.setHalfAperture(view.getHalfAperture());
    }
    return result;
}

double
SketchpadAppelFrame::getWeight(const Vector3Dd &point) const
{
    return view.isPerspective() ? 1.0 : 1.0 - 0.5 * (-point.dotProduct(toEye) - nearest) / depthRange;
}

Vector3Dd
SketchpadAppelFrame::transform(const Vector3Dd &point) const
{
    // Axes of the view of `getView`: right is y, up is z, to the eye is x
    if ( view.isPerspective() ) {
        const double size = DISTANCE / view.getDistance();
        const Vector3Dd fromEye = point.subtract(eye);
        return Vector3Dd(size * fromEye.dotProduct(toEye), size * fromEye.dotProduct(right),
            size * fromEye.dotProduct(up));
    }
    const double z = DISTANCE / getWeight(point);
    const double side = z * SketchpadView3(SketchpadView3::PERSPECTIVE).getHalfAperture() / view.getHalfSize();
    return Vector3Dd(-z, side * (point.dotProduct(right) - view.getCenterU()),
        side * (point.dotProduct(up) - view.getCenterV()));
}
