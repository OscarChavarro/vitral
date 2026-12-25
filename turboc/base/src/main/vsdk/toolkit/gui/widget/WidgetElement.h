#ifndef __WIDGET_ELEMENT__
#define __WIDGET_ELEMENT__

#include <stddef.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

class Widget;

class WidgetElement : public PresentationElement {
protected:
    /// BORROW: widget that holds this element, may be null; it outlives the element; never deleted
    /// here.
    Widget* contextRef;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetElement() : contextRef(NULL) {}
    virtual ~WidgetElement() {}

    virtual String toString() const = 0;
};

#endif
