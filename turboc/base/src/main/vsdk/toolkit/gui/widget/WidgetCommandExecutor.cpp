#include "vsdk/toolkit/gui/widget/WidgetCommandExecutor.h"

WidgetCommandExecutor::WidgetCommandExecutor()
{
}

WidgetCommandExecutor::~WidgetCommandExecutor()
{
}

void WidgetCommandExecutor::addIdToCommandCache(int id, const String& command)
{
    commandCache.put(id, command);
}

const String* WidgetCommandExecutor::getCommandFromId(int id) const
{
    return commandCache.get(id);
}

const Class WidgetCommandExecutor::CLASS = { "WidgetCommandExecutor", &PresentationElement::CLASS };

const Class *
WidgetCommandExecutor::getClass() const
{
    return &CLASS;
}
