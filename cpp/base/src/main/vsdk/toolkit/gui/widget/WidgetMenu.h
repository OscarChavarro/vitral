#ifndef __WIDGET_MENU__
#define __WIDGET_MENU__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/WidgetMenuElement.h"

/**
Menu (internal node of a menu tree). Children are owned by the `Widget`
context, not by the menu, as a submenu can also be registered as a popup.
*/
class WidgetMenu : public WidgetMenuElement {
private:
    /// ARENA: nodes of the menu tree of the `Widget` that holds this menu; deleted in
    /// `Widget::~Widget`.
    java::ArrayList<WidgetMenuElement*> children;
    java::String name;
    char mnemonic;
    java::String accelerator;

public:
    /// BORROW: `cRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetMenu(Widget* cRef);
    virtual ~WidgetMenu() {}

    java::ArrayList<WidgetMenuElement*>& getChildren();
    void setName(const java::String& n);
    /// ARENA: `iRef`: added to `children`; deleted in `Widget::~Widget` of the widget that holds
    /// this menu; never deleted here.
    void addChild(WidgetMenuElement* iRef);
    virtual java::String toString(int level) const override;
    virtual java::String toString() const override;
    virtual bool isMenu() const override { return true; }
    const java::String& getName() const;
    char getMnemonic() const;
    const java::String& getAccelerator() const;
};

#endif
