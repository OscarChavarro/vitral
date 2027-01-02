#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetMode.h"
#include "vsdk/toolkit/gui/widget/WidgetModePanel.h"

WidgetModePanel::WidgetModePanel(Widget* parentRef)
    : name(""), activeIndex(-1)
{
    contextRef = parentRef;
}

WidgetModePanel::~WidgetModePanel()
{
    for ( long i = 0; i < modes.size(); i++ ) {
        delete modes.get(i);
    }
}

const String& WidgetModePanel::getName() const
{
    return name;
}

void WidgetModePanel::setName(const String& newName)
{
    name = newName;
}

const ArrayList<WidgetMode*>& WidgetModePanel::getModes() const
{
    return modes;
}

void WidgetModePanel::addModeByName(const String& commandName,
                                    const ArrayList<String>& buttonGroupNames,
                                    const String& catalogName)
{
    if ( contextRef == NULL ) {
        return;
    }
    /// BORROW: result of `Widget::getCommandByName`; valid in this function; never deleted here.
    WidgetCommand* commandRef = contextRef->getCommandByName(commandName);

    if ( commandRef == NULL ) {
        return;
    }
    modes.add(new WidgetMode(commandRef, buttonGroupNames, catalogName));
    if ( activeIndex < 0 && commandRef->isEnabled() ) {
        setActiveMode(commandName);
    }
}

WidgetMode* WidgetModePanel::getActiveMode() const
{
    if ( activeIndex < 0 ) {
        return NULL;
    }
    return modes.get(activeIndex);
}

BOOLEAN WidgetModePanel::setActiveMode(const String& commandName)
{
    int index = -1;
    int i;
    for ( i = 0; i < modes.size() && index < 0; i++ ) {
        if ( modes.get(i)->getCommand()->getId().equals(commandName) ) {
            index = i;
        }
    }
    if ( index < 0 || !modes.get(index)->getCommand()->isEnabled() ) {
        return FALSE;
    }
    activeIndex = index;
    for ( i = 0; i < modes.size(); i++ ) {
        modes.get(i)->getCommand()->setActive(i == index);
    }
    return TRUE;
}

String WidgetModePanel::toString() const
{
    return String("ModePanel \"") + name + "\" with " +
        String::valueOf((long)modes.size()) + " modes\n";
}

const Class WidgetModePanel::CLASS = { "WidgetModePanel", &WidgetElement::CLASS };

const Class *
WidgetModePanel::getClass() const
{
    return &CLASS;
}
