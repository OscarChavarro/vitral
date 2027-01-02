#ifndef __WIDGET_MODE__
#define __WIDGET_MODE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class WidgetCommand;

/**
A mode of a WidgetModePanel: the command that shows it, and the names of what it
shows.
*/
class WidgetMode {
private:
    /// BORROW: command of the `Widget` context, which outlives this object; never deleted here.
    WidgetCommand* commandRef;
    ArrayList<String> buttonGroupNames;
    String catalogName;

public:
    /// BORROW: `commandRef`: kept in attribute `commandRef`; never deleted here.
    WidgetMode(WidgetCommand* commandRef, const ArrayList<String>& buttonGroupNames,
               const String& catalogName)
        : commandRef(commandRef), buttonGroupNames(buttonGroupNames), catalogName(catalogName) {}

    /// BORROW (return): attribute `commandRef`; never deleted by the caller.
    WidgetCommand* getCommand() const { return commandRef; }
    const ArrayList<String>& getButtonGroupNames() const { return buttonGroupNames; }

    /**
    @return the name of its WidgetCatalog, empty (null in Java) when it has none
    */
    const String& getCatalogName() const { return catalogName; }
};

#endif
