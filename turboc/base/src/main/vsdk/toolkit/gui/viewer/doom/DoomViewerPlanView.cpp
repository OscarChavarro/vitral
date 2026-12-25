#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

const double DoomViewerPlanView::FILL = 0.9;
const double DoomViewerPlanView::CLEARANCE = 1000.0;

void DoomViewerPlanView::frame(Camera* cameraRef, const Vector3Dd& minimum,
                               const Vector3Dd& maximum)
{
    const Vector3Dd center = minimum.add(maximum).multiply(0.5);
    const Vector3Dd size = maximum.subtract(minimum);
    const double aspect = Math::max(1.0, cameraRef->getViewportXSize()) /
        Math::max(1.0, cameraRef->getViewportYSize());
    const double halfHeight = Math::max(1.0,
        Math::max(size.y() / 2.0, size.x() / 2.0 / aspect));

    cameraRef->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    cameraRef->setOrthogonalZoom(FILL / halfHeight);
    cameraRef->setPosition(Vector3Dd(center.x(), center.y(),
        maximum.z() + CLEARANCE));
    cameraRef->setUpDirect(Vector3Dd(0, 1, 0));
    cameraRef->setFocusedPositionMaintainingOrthogonality(center);
    cameraRef->setNearPlaneDistance(1.0);
    cameraRef->setFarPlaneDistance(2.0 * CLEARANCE + size.z());
}
