#ifndef __WIDGET_BOOLEAN_VARIABLE__
#define __WIDGET_BOOLEAN_VARIABLE__

#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

class Image;

/**
A variable of type "Boolean", whose range is always "false, true", with the
images that show its states.

C++ port note: the images belong to the caller.
*/
class WidgetBooleanVariable : public WidgetVariable {
private:
    /// BORROW: image of the caller, may be null; must outlive this variable; never deleted here.
    Image* imageForTrueStateRef;
    /// BORROW: image of the caller, may be null; must outlive this variable; never deleted here.
    Image* imageForFalseStateRef;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetBooleanVariable();
    virtual ~WidgetBooleanVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    /// BORROW (return): attribute `imageForTrueStateRef`; never deleted by the caller.
    Image* getImageForTrueState() const;
    /// BORROW (return): attribute `imageForFalseStateRef`; never deleted by the caller.
    Image* getImageForFalseState() const;

    /**
    @throws UnsupportedOperationException always: the range of a boolean is
    fixed
    */
    virtual void setValidRange(const String& vr);

    /// BORROW: `imageForTrueStateRef`: kept in attribute `imageForTrueStateRef` (see its owner);
    /// never deleted here.
    void setImageForTrueState(Image* imageForTrueStateRef);
    /// BORROW: `imageForFalseStateRef`: kept in attribute `imageForFalseStateRef` (see its owner);
    /// never deleted here.
    void setImageForFalseState(Image* imageForFalseStateRef);
};

#endif
