#ifndef __WIDGET_VECTOR3D_VARIABLE__
#define __WIDGET_VECTOR3D_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
A variable of type "Vector3Dd".
*/
class WidgetVector3DVariable : public WidgetVariable {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetVector3DVariable();
    virtual ~WidgetVector3DVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    virtual void setValidRange(const String& vr);
};

#endif
