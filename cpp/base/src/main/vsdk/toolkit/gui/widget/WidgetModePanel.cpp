#include "java/util/ArrayList.txx"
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

const java::String& WidgetModePanel::getName() const
{
    return name;
}

void WidgetModePanel::setName(const java::String& newName)
{
    name = newName;
}

const java::ArrayList<WidgetMode*>& WidgetModePanel::getModes() const
{
    return modes;
}

void WidgetModePanel::addModeByName(const java::String& commandName,
                                    const java::ArrayList<java::String>& buttonGroupNames,
                                    const java::String& catalogName)
{
    if ( contextRef == nullptr ) {
        return;
    }
    /// BORROW: result of `Widget::getCommandByName`; valid in this function; never deleted here.
    WidgetCommand* commandRef = contextRef->getCommandByName(commandName);

    if ( commandRef == nullptr ) {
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
        return nullptr;
    }
    return modes.get(activeIndex);
}

bool WidgetModePanel::setActiveMode(const java::String& commandName)
{
    int index = -1;
    for ( int i = 0; i < modes.size() && index < 0; i++ ) {
        if ( modes.get(i)->getCommand()->getId().equals(commandName) ) {
            index = i;
        }
    }
    if ( index < 0 || !modes.get(index)->getCommand()->isEnabled() ) {
        return false;
    }
    activeIndex = index;
    for ( int i = 0; i < modes.size(); i++ ) {
        modes.get(i)->getCommand()->setActive(i == index);
    }
    return true;
}

java::String WidgetModePanel::toString() const
{
    return java::String("ModePanel \"") + name + "\" with " +
        java::String::valueOf((long)modes.size()) + " modes\n";
}
