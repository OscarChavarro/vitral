#ifndef __RY_GZM_INTRCTN_TCHNQS__
#define __RY_GZM_INTRCTN_TCHNQS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/KeyEvent.h"

class InputGizmo;
class RayGizmo;

/**
Keyboard interaction for a RayGizmo. The ray can be toggled with one of the
configured activation keys and then controlled from the numeric keypad:
NUM4/NUM6 move X, NUM2/NUM8 move Y, NUM1/NUM7 move Z, NUM* and NUM/ change
yaw, and NUM+/NUM- change pitch. Regular numeric editing is delegated to the
gizmo's five-field InputGizmo: x, y, z, yaw and pitch.
*/
class RayGizmoInteractionTechniques {
private:
    static const double ORIGIN_STEP;
    static const double ANGLE_STEP_DEGREES;

    /// BORROW: gizmo of the caller, may be null; must outlive this object; never deleted here.
    RayGizmo* gizmoRef;
    ArrayList<int> activationKeys;
    BOOLEAN active;
    Vector3Dd origin;
    double yawInDegrees;
    double pitchInDegrees;

    void initialize();
    BOOLEAN processNumericPadCommand(const KeyEvent& event);
    BOOLEAN isActivationKey(const KeyEvent& event) const;
    Ray currentRay() const;
    void applyRay();
    void applyInputGizmoValues();
    void updateInputGizmo();
    void updateAnglesFromDirection(const Vector3Dd& direction);
    Vector3Dd direction() const;
    void clampPitch();

public:
    /// BORROW: `gizmoRef`: kept in attribute `gizmoRef` (see its owner); never deleted here.
    RayGizmoInteractionTechniques(RayGizmo* gizmoRef);
    /// BORROW: `gizmoRef`: kept in attribute `gizmoRef` (see its owner); never deleted here.
    RayGizmoInteractionTechniques(RayGizmo* gizmoRef, int activationKey1);
    /// BORROW: `gizmoRef`: kept in attribute `gizmoRef` (see its owner); never deleted here.
    RayGizmoInteractionTechniques(RayGizmo* gizmoRef, int activationKey1,
                                  int activationKey2);
    ~RayGizmoInteractionTechniques();

    BOOLEAN isActive() const;
    void setActive(BOOLEAN active);
    /// BORROW (return): result of `RayGizmo::getInputGizmo`; never deleted by the caller.
    InputGizmo* getInputGizmo();
    BOOLEAN processKeyPressedEvent(const KeyEvent& event);
    /// BORROW: `rayRef`: valid during the call; never deleted here.
    void setRay(const Ray* rayRef);
};

#endif
