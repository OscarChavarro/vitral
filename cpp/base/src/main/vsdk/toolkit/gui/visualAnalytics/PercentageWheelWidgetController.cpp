#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

PercentageWheelWidgetController::PercentageWheelWidgetController(
    PercentageWheelWidget* controlledWidgetRef) :
    controlledWidgetRef(controlledWidgetRef)
{
}

bool PercentageWheelWidgetController::processMousePressedEvent(
    const MouseEvent& e, Camera& c)
{
    int i = selectSector(e.getX(), e.getY(), c);
    if ( i == -1 ) {
        return false;
    }
    controlledWidgetRef->setSelectedSector(i);
    return true;
}

bool PercentageWheelWidgetController::processMouseReleasedEvent(const MouseEvent&)
{
    return false;
}

bool PercentageWheelWidgetController::processMouseClickedEvent(const MouseEvent&)
{
    return false;
}

bool PercentageWheelWidgetController::processMouseMovedEvent(
    const MouseEvent& e, Camera& c)
{
    int i = selectSector(e.getX(), e.getY(), c);
    if ( i == -1 ) {
        return false;
    }
    controlledWidgetRef->setHighligtedSector(i);
    return true;
}

int PercentageWheelWidgetController::selectSector(int x, int y, Camera& c) const
{
    /// BORROW: result of `PercentageWheelWidget::getDataset`; valid in this function; never deleted
    /// here.
    VisualVariableSet* datasetRef = controlledWidgetRef->getDataset();
    if ( datasetRef == nullptr || datasetRef->getDoubles().isEmpty() ) {
        return -1;
    }
    Vector3Dd p = controlledWidgetRef->getPosition();
    c.updateVectors();
    InfinitePlane plane(Vector3Dd(0, 0, 1), p);
    /// OWN: deleted in this function.
    Ray* hit = plane.doIntersectionFirstHit(CameraRaySampler(c).generateRay(x, y));
    if ( hit == nullptr ) {
        return -1;
    }

    Vector3Dd inPlane = hit->getOrigin().add(
        hit->getDirection().multiply(hit->getT())).subtract(p);
    delete hit;
    double r = inPlane.length();
    double angle = java::Math::toDegrees(inPlane.obtainSphericalThetaAngle());

    r = r / controlledWidgetRef->getScale();

    if ( r < controlledWidgetRef->getInnerRadius() ) {
        // User has click inside label center, nothing happens
        return -1;
    }
    else if ( r > controlledWidgetRef->getOuterRadius() +
                  controlledWidgetRef->getBorderWidth() ) {
        // User has click outside wheel, nothing happens
        return -1;
    }

    int N = (int)datasetRef->getDoubles().size();
    int i = (int)std::floor(angle * (((double)N) / 360.0));
    return i < N - 1 ? i : N - 1;
}

PercentageWheelWidget* PercentageWheelWidgetController::getControlledWidget() const
{
    return controlledWidgetRef;
}
