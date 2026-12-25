#ifndef __WIDGET_MENU_ITEM__
#define __WIDGET_MENU_ITEM__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuElement.h"

class WidgetMenuItem : public WidgetMenuElement {
private:
    String name;
    BOOLEAN hasName;
    String commandName;
    BOOLEAN hasCommandName;
    BOOLEAN isSeparatorFlag;
    BOOLEAN isGrayedFlag;
    BOOLEAN isCheckableFlag;
    BOOLEAN isCheckedFlag;
    char mnemonic;
    String accelerator;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `cRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetMenuItem(Widget* cRef);
    virtual ~WidgetMenuItem() {}

    BOOLEAN isSeparator() const;
    BOOLEAN isGrayed() const;
    BOOLEAN isCheckable() const;
    BOOLEAN isChecked() const;
    void setName(const String& n);
    String getName() const;
    String getCommandName() const;
    void setCommandName(const String& a);
    void addModifier(const String& m);
    virtual String toString(int level) const;
    virtual String toString() const;
    char getMnemonic() const;
    const String& getAccelerator() const;
};

#endif
