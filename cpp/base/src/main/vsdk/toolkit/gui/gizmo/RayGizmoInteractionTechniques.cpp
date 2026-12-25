#include "java/lang/Math.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmoInteractionTechniques.h"

const double RayGizmoInteractionTechniques::ORIGIN_STEP = 0.1;
const double RayGizmoInteractionTechniques::ANGLE_STEP_DEGREES = 5.0;

RayGizmoInteractionTechniques::RayGizmoInteractionTechniques(RayGizmo* gizmoRef)
    : gizmoRef(gizmoRef), active(false), origin(0, 0, 0),
      yawInDegrees(0.0), pitchInDegrees(0.0)
{
    Ray ray = currentRay();
    origin = ray.getOrigin();
    updateAnglesFromDirection(ray.getDirection());
    active = gizmoRef != 0 && gizmoRef->isVisible();
    updateInputGizmo();
}

RayGizmoInteractionTechniques::RayGizmoInteractionTechniques(
    RayGizmo* gizmoRef, int activationKey1)
    : RayGizmoInteractionTechniques(gizmoRef)
{
    activationKeys.add(activationKey1);
}

RayGizmoInteractionTechniques::RayGizmoInteractionTechniques(
    RayGizmo* gizmoRef, int activationKey1, int activationKey2)
    : RayGizmoInteractionTechniques(gizmoRef)
{
    activationKeys.add(activationKey1);
    activationKeys.add(activationKey2);
}

RayGizmoInteractionTechniques::~RayGizmoInteractionTechniques()
{
}

bool RayGizmoInteractionTechniques::isActive() const
{
    return active;
}

void RayGizmoInteractionTechniques::setActive(bool active)
{
    this->active = active;
    if ( gizmoRef == 0 ) {
        return;
    }
    gizmoRef->setVisible(active);
    gizmoRef->setDisableAfterElapsedSeconds(
        active ? INFINITY : RayGizmo::DEFAULT_DISABLE_TIME);
    if ( active ) {
        applyRay();
    }
}

InputGizmo* RayGizmoInteractionTechniques::getInputGizmo()
{
    return gizmoRef != 0 ? gizmoRef->getInputGizmo() : 0;
}

bool RayGizmoInteractionTechniques::processKeyPressedEvent(const KeyEvent& event)
{
    if ( gizmoRef == 0 ) {
        return false;
    }
    active = gizmoRef->isVisible();
    if ( isActivationKey(event) || event.getKeycode() == KeyEvent::KEY_NUM5 ) {
        setActive(!active);
        return true;
    }
    if ( !active ) {
        return false;
    }
    if ( processNumericPadCommand(event) ) {
        getInputGizmo()->cancelEditing();
        applyRay();
        return true;
    }
    if ( getInputGizmo()->consumesKey(event) ) {
        getInputGizmo()->processKeyPressedEvent(event);
        if ( getInputGizmo()->consumeCommit() ) {
            applyInputGizmoValues();
            getInputGizmo()->cancelEditing();
            applyRay();
        }
        return true;
    }
    return false;
}

void RayGizmoInteractionTechniques::setRay(const Ray* rayRef)
{
    if ( rayRef == 0 || gizmoRef == 0 ) {
        return;
    }
    origin = rayRef->getOrigin();
    updateAnglesFromDirection(rayRef->getDirection());
    updateInputGizmo();
    gizmoRef->setRay(*rayRef, 0.0);
}

bool RayGizmoInteractionTechniques::processNumericPadCommand(const KeyEvent& event)
{
    switch ( event.getKeycode() ) {
      case KeyEvent::KEY_NUM4:
        origin = origin.add(Vector3Dd(-ORIGIN_STEP, 0, 0));
        return true;
      case KeyEvent::KEY_NUM6:
        origin = origin.add(Vector3Dd(ORIGIN_STEP, 0, 0));
        return true;
      case KeyEvent::KEY_NUM2:
        origin = origin.add(Vector3Dd(0, -ORIGIN_STEP, 0));
        return true;
      case KeyEvent::KEY_NUM8:
        origin = origin.add(Vector3Dd(0, ORIGIN_STEP, 0));
        return true;
      case KeyEvent::KEY_NUM1:
        origin = origin.add(Vector3Dd(0, 0, -ORIGIN_STEP));
        return true;
      case KeyEvent::KEY_NUM7:
        origin = origin.add(Vector3Dd(0, 0, ORIGIN_STEP));
        return true;
      case KeyEvent::KEY_NUMASTERISK:
        yawInDegrees -= ANGLE_STEP_DEGREES;
        return true;
      case KeyEvent::KEY_NUMSLASH:
        yawInDegrees += ANGLE_STEP_DEGREES;
        return true;
      case KeyEvent::KEY_NUMPLUS:
        pitchInDegrees += ANGLE_STEP_DEGREES;
        clampPitch();
        return true;
      case KeyEvent::KEY_NUMMINUS:
        pitchInDegrees -= ANGLE_STEP_DEGREES;
        clampPitch();
        return true;
      case KeyEvent::KEY_NUM9:
        gizmoRef->setMaxNumOfReflections(gizmoRef->getMaxNumOfReflections() + 1);
        return true;
      case KeyEvent::KEY_NUM3:
        gizmoRef->setMaxNumOfReflections(gizmoRef->getMaxNumOfReflections() - 1);
        return true;
      default:
        return false;
    }
}

bool RayGizmoInteractionTechniques::isActivationKey(const KeyEvent& event) const
{
    for ( long i = 0; i < activationKeys.size(); i++ ) {
        if ( event.getKeycode() == activationKeys.get(i) ) {
            return true;
        }
    }
    return false;
}

Ray RayGizmoInteractionTechniques::currentRay() const
{
    return gizmoRef != 0 ?
        Ray(gizmoRef->getPosition(), gizmoRef->getDirection()) :
        Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));
}

void RayGizmoInteractionTechniques::applyRay()
{
    updateInputGizmo();
    gizmoRef->setRay(Ray(origin, direction()), 0.0);
}

void RayGizmoInteractionTechniques::applyInputGizmoValues()
{
    java::ArrayList<double> values = getInputGizmo()->getValuesWithEdits();

    origin = Vector3Dd(values.get(0), values.get(1), values.get(2));
    yawInDegrees = values.get(3);
    pitchInDegrees = values.get(4);
    clampPitch();
}

void RayGizmoInteractionTechniques::updateInputGizmo()
{
    /// BORROW: result of `RayGizmoInteractionTechniques::getInputGizmo`; valid in this function;
    /// never deleted here.
    InputGizmo* inputRef = getInputGizmo();

    if ( inputRef == 0 ) {
        return;
    }
    inputRef->setValue(0, origin.x());
    inputRef->setValue(1, origin.y());
    inputRef->setValue(2, origin.z());
    inputRef->setValue(3, yawInDegrees);
    inputRef->setValue(4, pitchInDegrees);
}

void RayGizmoInteractionTechniques::updateAnglesFromDirection(
    const Vector3Dd& direction)
{
    Vector3Dd d = direction.length() > 1e-9 ?
        direction.normalized() : Vector3Dd(0, 0, 1);

    yawInDegrees = std::atan2(d.y(), d.x()) * 180.0 / M_PI;
    pitchInDegrees = std::asin(java::Math::max(-1.0, java::Math::min(1.0, d.z()))) *
        180.0 / M_PI;
    clampPitch();
}

Vector3Dd RayGizmoInteractionTechniques::direction() const
{
    double yaw = yawInDegrees * M_PI / 180.0;
    double pitch = pitchInDegrees * M_PI / 180.0;
    double cp = std::cos(pitch);

    return Vector3Dd(
        cp * std::cos(yaw),
        cp * std::sin(yaw),
        std::sin(pitch));
}

void RayGizmoInteractionTechniques::clampPitch()
{
    if ( pitchInDegrees > 89.0 ) {
        pitchInDegrees = 89.0;
    }
    if ( pitchInDegrees < -89.0 ) {
        pitchInDegrees = -89.0;
    }
}
