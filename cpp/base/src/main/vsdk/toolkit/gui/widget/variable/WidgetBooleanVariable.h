#ifndef __WIDGET_BOOLEAN_VARIABLE__
#define __WIDGET_BOOLEAN_VARIABLE__

#include "java/lang/UnsupportedOperationException.h"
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
    WidgetBooleanVariable() :
        WidgetVariable(), imageForTrueStateRef(nullptr), imageForFalseStateRef(nullptr)
    {
        this->validRange = "false, true";
    }

    virtual ~WidgetBooleanVariable() {}

    virtual java::String getType() const override
    {
        return "Boolean";
    }

    virtual java::String getValidRange() const override
    {
        return validRange;
    }

    /// BORROW (return): attribute `imageForTrueStateRef`; never deleted by the caller.
    Image* getImageForTrueState() const
    {
        return imageForTrueStateRef;
    }

    /// BORROW (return): attribute `imageForFalseStateRef`; never deleted by the caller.
    Image* getImageForFalseState() const
    {
        return imageForFalseStateRef;
    }

    /**
    @throws java::UnsupportedOperationException always: the range of a
    boolean is fixed
    */
    virtual void setValidRange(const java::String& /*vr*/) override
    {
        throw java::UnsupportedOperationException("Not supported yet.");
    }

    /// BORROW: `imageForTrueStateRef`: kept in attribute `imageForTrueStateRef` (see its owner);
    /// never deleted here.
    void setImageForTrueState(Image* imageForTrueStateRef)
    {
        this->imageForTrueStateRef = imageForTrueStateRef;
    }

    /// BORROW: `imageForFalseStateRef`: kept in attribute `imageForFalseStateRef` (see its owner);
    /// never deleted here.
    void setImageForFalseState(Image* imageForFalseStateRef)
    {
        this->imageForFalseStateRef = imageForFalseStateRef;
    }
};

#endif
