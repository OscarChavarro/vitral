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
    Image* imageForTrueState;
    Image* imageForFalseState;

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    WidgetBooleanVariable();
    virtual ~WidgetBooleanVariable() {}

    virtual String getType() const;
    virtual String getValidRange() const;
    Image* getImageForTrueState() const;
    Image* getImageForFalseState() const;

    /**
    @throws UnsupportedOperationException always: the range of a boolean is
    fixed
    */
    virtual void setValidRange(const String& vr);

    void setImageForTrueState(Image* imageForTrueState);
    void setImageForFalseState(Image* imageForFalseState);
};

#endif
