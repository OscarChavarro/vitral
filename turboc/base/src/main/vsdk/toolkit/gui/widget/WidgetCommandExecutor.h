#ifndef __WIDGET_COMMAND_EXECUTOR__
#define __WIDGET_COMMAND_EXECUTOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

/**
Executes the commands of a menu, and keeps the name of the command of each
number that the window system uses for it.
*/
class WidgetCommandExecutor : public PresentationElement {
private:
    HashMap<int, String> commandCache;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    WidgetCommandExecutor();
    virtual ~WidgetCommandExecutor();

    void addIdToCommandCache(int id, const String& command);

    /**
    @return the command of the given number, or null
    */
    /// BORROW (return): text stored in this object, or null; valid while its command is not
    /// changed; never deleted by the caller.
    const String* getCommandFromId(int id) const;

    virtual BOOLEAN executeMenuCommand(const String& inIdCommand) = 0;
};

#endif
