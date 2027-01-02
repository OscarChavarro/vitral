#include "vsdk/toolkit/gui/widget/WidgetCommandExecutor.h"

WidgetCommandExecutor::WidgetCommandExecutor()
{
}

WidgetCommandExecutor::~WidgetCommandExecutor()
{
}

void WidgetCommandExecutor::addIdToCommandCache(int id, const java::String& command)
{
    commandCache.put(id, command);
}

const java::String* WidgetCommandExecutor::getCommandFromId(int id) const
{
    return commandCache.get(id);
}
