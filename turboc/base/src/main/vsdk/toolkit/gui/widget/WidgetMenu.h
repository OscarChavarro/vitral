#ifndef __WIDGET_MENU__
#define __WIDGET_MENU__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuElement.h"

/**
Menu (internal node of a menu tree). Children are owned by the `Widget`
context, not by the menu, as a submenu can also be registered as a popup.
*/
class WidgetMenu : public WidgetMenuElement {
private:
    /// ARENA: nodes of the menu tree of the `Widget` that holds this menu; deleted in
    /// `Widget::~Widget`.
    ArrayList<WidgetMenuElement*> children;
    String name;
    char mnemonic;
    String accelerator;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `cRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetMenu(Widget* cRef);
    virtual ~WidgetMenu() {}

    ArrayList<WidgetMenuElement*>& getChildren();
    void setName(const String& n);
    /// ARENA: `iRef`: added to `children`; deleted in `Widget::~Widget` of the widget that holds
    /// this menu; never deleted here.
    void addChild(WidgetMenuElement* iRef);
    virtual String toString(int level) const;
    virtual String toString() const;
    virtual BOOLEAN isMenu() const { return TRUE; }
    const String& getName() const;
    char getMnemonic() const;
    const String& getAccelerator() const;
};

#endif
