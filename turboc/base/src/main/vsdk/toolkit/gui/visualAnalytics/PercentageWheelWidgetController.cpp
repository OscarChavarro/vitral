#include <math.h>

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

BOOLEAN PercentageWheelWidgetController::processMousePressedEvent(
    const MouseEvent& e, Camera& c)
{
    int i = selectSector(e.getX(), e.getY(), c);
    if ( i == -1 ) {
        return FALSE;
    }
    controlledWidgetRef->setSelectedSector(i);
    return TRUE;
}

BOOLEAN PercentageWheelWidgetController::processMouseReleasedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN PercentageWheelWidgetController::processMouseClickedEvent(const MouseEvent&)
{
    return FALSE;
}

BOOLEAN PercentageWheelWidgetController::processMouseMovedEvent(
    const MouseEvent& e, Camera& c)
{
    int i = selectSector(e.getX(), e.getY(), c);
    if ( i == -1 ) {
        return FALSE;
    }
    controlledWidgetRef->setHighligtedSector(i);
    return TRUE;
}

int PercentageWheelWidgetController::selectSector(int x, int y, Camera& c) const
{
    /// BORROW: result of `PercentageWheelWidget::getDataset`; valid in this function; never deleted
    /// here.
    VisualVariableSet* datasetRef = controlledWidgetRef->getDataset();
    if ( datasetRef == NULL || datasetRef->getDoubles().isEmpty() ) {
        return -1;
    }
    Vector3Dd p = controlledWidgetRef->getPosition();
    c.updateVectors();
    InfinitePlane plane(Vector3Dd(0, 0, 1), p);
    /// OWN: deleted in this function.
    Ray* hit = plane.doIntersectionFirstHit(CameraRaySampler(c).generateRay(x, y));
    if ( hit == NULL ) {
        return -1;
    }

    Vector3Dd inPlane = hit->getOrigin().add(
        hit->getDirection().multiply(hit->getT())).subtract(p);
    delete hit;
    double r = inPlane.length();
    double angle = Math::toDegrees(inPlane.obtainSphericalThetaAngle());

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
    int i = (int)floor(angle * (((double)N) / 360.0));
    return i < N - 1 ? i : N - 1;
}

PercentageWheelWidget* PercentageWheelWidgetController::getControlledWidget() const
{
    return controlledWidgetRef;
}

const Class PercentageWheelWidgetController::CLASS = { "PercentageWheelWidgetController", &Controller::CLASS };

const Class *
PercentageWheelWidgetController::getClass() const
{
    return &CLASS;
}
