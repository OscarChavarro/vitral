#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadViewCamera.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"

void
SketchpadViewCamera::configure(const SketchpadView3 &view, double reach, Camera &outCamera)
{
    Vector3Dd right;
    Vector3Dd up;
    Vector3Dd toEye;
    view.getAxes(right, up, toEye);
    const Vector3Dd front = toEye.multiply(-1.0);
    const Vector3Dd left = right.multiply(-1.0);
    outCamera.setRotation(Matrix4x4d()
        .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
        .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
        .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z()));
    if ( view.isPerspective() ) {
        const double nearest = SketchpadView3::NEAR_LIMIT * view.getDistance();
        outCamera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
        outCamera.setPosition(view.getEye());
        outCamera.setFov(2.0 * std::atan(view.getHalfAperture()) * 180.0 / java::Math::PI);
        outCamera.setNearPlaneDistance(nearest);
        outCamera.setFarPlaneDistance(java::Math::max(reach, 2.0 * nearest));
    }
    else {
        outCamera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
        outCamera.setPosition(right.multiply(view.getCenterU()).add(up.multiply(view.getCenterV())).add(
            toEye.multiply(2.0 * reach)));
        outCamera.setOrthogonalZoom(1.0 / view.getHalfSize());
        outCamera.setNearPlaneDistance(reach);
        outCamera.setFarPlaneDistance(3.0 * reach);
    }
    outCamera.updateViewportResize(1024, 1024);
}
