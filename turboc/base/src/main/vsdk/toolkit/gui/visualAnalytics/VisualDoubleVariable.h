#ifndef __VISUAL_DOUBLE_VARIABLE__
#define __VISUAL_DOUBLE_VARIABLE__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

/**
A named value, with its description, as shown by visual analytics widgets.

Turbo C++ port note: an empty name or description stands for Java's null one.
*/
class VisualDoubleVariable : public PresentationElement {
private:
    String name;
    String description;
    double currentValue;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    VisualDoubleVariable() : name(""), description(""), currentValue(0) {}
    virtual ~VisualDoubleVariable() {}

    const String& getName() const { return name; }
    void setName(const String& value) { name = value; }
    const String& getDescription() const { return description; }
    void setDescription(const String& value) { description = value; }
    double getCurrentValue() const { return currentValue; }
    void setCurrentValue(double value) { currentValue = value; }
};

#endif
