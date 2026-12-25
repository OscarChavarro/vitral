#ifndef __WIDGET_ELEMENT__
#define __WIDGET_ELEMENT__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

class Widget;

class WidgetElement : public PresentationElement {
protected:
    /// BORROW: widget that holds this element, may be null; it outlives the element; never deleted
    /// here.
    Widget* contextRef;

public:
    WidgetElement() : contextRef(nullptr) {}
    virtual ~WidgetElement() {}

    virtual java::String toString() const = 0;
};

#endif
