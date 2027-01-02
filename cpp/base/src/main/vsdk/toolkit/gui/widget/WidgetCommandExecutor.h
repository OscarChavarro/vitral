#ifndef __WIDGET_COMMAND_EXECUTOR__
#define __WIDGET_COMMAND_EXECUTOR__

#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

/**
Executes the commands of a menu, and keeps the name of the command of each
number that the window system uses for it.
*/
class WidgetCommandExecutor : public PresentationElement {
private:
    java::HashMap<int, java::String> commandCache;

public:
    WidgetCommandExecutor();
    virtual ~WidgetCommandExecutor();

    void addIdToCommandCache(int id, const java::String& command);

    /**
    @return the command of the given number, or null
    */
    /// BORROW (return): text stored in this object, or null; valid while its command is not
    /// changed; never deleted by the caller.
    const java::String* getCommandFromId(int id) const;

    virtual bool executeMenuCommand(const java::String& inIdCommand) = 0;
};

#endif
