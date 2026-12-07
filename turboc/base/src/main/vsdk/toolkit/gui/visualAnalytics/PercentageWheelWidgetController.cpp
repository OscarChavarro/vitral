#include <math.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

PercentageWheelWidgetController::PercentageWheelWidgetController(
    PercentageWheelWidget* controlledWidget) :
    controlledWidget(controlledWidget)
{
}

BOOLEAN PercentageWheelWidgetController::processMousePressedEvent(
    const MouseEvent& e, Camera& c)
{
    int i = selectSector(e.getX(), e.getY(), c);
    if ( i == -1 ) {
        return FALSE;
    }
    controlledWidget->setSelectedSector(i);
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
    controlledWidget->setHighligtedSector(i);
    return TRUE;
}

int PercentageWheelWidgetController::selectSector(int x, int y, Camera& c) const
{
    VisualVariableSet* dataset = controlledWidget->getDataset();
    if ( dataset == NULL || dataset->getDoubles().isEmpty() ) {
        return -1;
    }
    Vector3Dd p = controlledWidget->getPosition();
    c.updateVectors();
    InfinitePlane plane(Vector3Dd(0, 0, 1), p);
    Ray* hit = plane.doIntersectionFirstHit(CameraRaySampler(c).generateRay(x, y));
    if ( hit == NULL ) {
        return -1;
    }

    Vector3Dd inPlane = hit->getOrigin().add(
        hit->getDirection().multiply(hit->getT())).subtract(p);
    delete hit;
    double r = inPlane.length();
    double angle = Math::toDegrees(inPlane.obtainSphericalThetaAngle());

    r = r / controlledWidget->getScale();

    if ( r < controlledWidget->getInnerRadius() ) {
        // User has click inside label center, nothing happens
        return -1;
    }
    else if ( r > controlledWidget->getOuterRadius() +
                  controlledWidget->getBorderWidth() ) {
        // User has click outside wheel, nothing happens
        return -1;
    }

    int N = (int)dataset->getDoubles().size();
    int i = (int)floor(angle * (((double)N) / 360.0));
    return i < N - 1 ? i : N - 1;
}

PercentageWheelWidget* PercentageWheelWidgetController::getControlledWidget() const
{
    return controlledWidget;
}

const Class PercentageWheelWidgetController::CLASS = { "PercentageWheelWidgetController", &Controller::CLASS };

const Class *
PercentageWheelWidgetController::getClass() const
{
    return &CLASS;
}
