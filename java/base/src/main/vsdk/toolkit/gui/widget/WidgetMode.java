package vsdk.toolkit.gui.widget;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
A mode of a WidgetModePanel: the command that shows it, and the names of what it
shows.
*/
public class WidgetMode {
    /// BORROW: command of the `Widget` context, which outlives this object.
    private final WidgetCommand commandRef;
    private final List<String> buttonGroupNames;
    private final String catalogName;

    /// BORROW: `commandRef`: kept in attribute `commandRef`.
    public WidgetMode(WidgetCommand commandRef, List<String> buttonGroupNames, String catalogName)
    {
        this.commandRef = commandRef;
        this.buttonGroupNames = Collections.unmodifiableList(new ArrayList<String>(buttonGroupNames));
        this.catalogName = catalogName;
    }

    /// BORROW (return): attribute `commandRef`.
    public WidgetCommand getCommand()
    {
        return commandRef;
    }

    public List<String> getButtonGroupNames()
    {
        return buttonGroupNames;
    }

    /**
    @return the name of its WidgetCatalog, or null when it has none
    */
    public String getCatalogName()
    {
        return catalogName;
    }
}
