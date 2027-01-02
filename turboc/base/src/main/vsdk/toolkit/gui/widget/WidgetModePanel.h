#ifndef __WIDGET_MODE_PANEL__
#define __WIDGET_MODE_PANEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/WidgetElement.h"

class WidgetMode;

/**
A group of modes where one is active, each one with its own content: button
groups and a catalog. The active mode is the one whose command is active, so
there is one state and not two.
*/
class WidgetModePanel : public WidgetElement {
private:
    String name;
    /// OWN: elements deleted in `WidgetModePanel::~WidgetModePanel`.
    ArrayList<WidgetMode*> modes;
    int activeIndex;

    WidgetModePanel(const WidgetModePanel& other);
    WidgetModePanel& operator=(const WidgetModePanel& other);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `parentRef`: kept in attribute `contextRef` (see its owner); never deleted here.
    explicit WidgetModePanel(Widget* parentRef);
    virtual ~WidgetModePanel();

    const String& getName() const;
    void setName(const String& newName);
    const ArrayList<WidgetMode*>& getModes() const;

    /**
    Adds a mode; the first one that is enabled is the active one. Nothing is
    added when the context has no such command.
    @param catalogName empty (null in Java) for none
    */
    void addModeByName(const String& commandName, const ArrayList<String>& buttonGroupNames,
                       const String& catalogName);
    /// BORROW (return): element of `modes`, or null when there is no enabled mode; never deleted by
    /// the caller.
    WidgetMode* getActiveMode() const;

    /**
    @param commandName id of the command of the mode
    @return false, and no change, when there is no such mode or it is disabled
    */
    BOOLEAN setActiveMode(const String& commandName);
    virtual String toString() const;
};

#endif
