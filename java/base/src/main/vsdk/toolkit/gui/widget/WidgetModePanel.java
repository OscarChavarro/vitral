package vsdk.toolkit.gui.widget;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
A group of modes where one is active, each one with its own content: button
groups and a catalog. The active mode is the one whose command is active, so
there is one state and not two.
*/
public class WidgetModePanel extends WidgetElement {
    private String name;
    /// OWN: part of this object.
    private final ArrayList<WidgetMode> modes;
    private int activeIndex;

    /// BORROW: `parentRef`: kept in attribute `contextRef`.
    public WidgetModePanel(Widget parentRef)
    {
        contextRef = parentRef;
        modes = new ArrayList<WidgetMode>();
        activeIndex = -1;
    }

    public String getName()
    {
        return name;
    }

    public void setName(String newName)
    {
        name = newName;
    }

    public List<WidgetMode> getModes()
    {
        return Collections.unmodifiableList(modes);
    }

    /**
    Adds a mode; the first one that is enabled is the active one. Nothing is
    added when the context has no such command.
    @param catalogName null for none
    */
    public void addModeByName(String commandName, List<String> buttonGroupNames, String catalogName)
    {
        /// BORROW: result of `Widget.getCommandByName`; valid in this method.
        WidgetCommand commandRef = contextRef == null ? null : contextRef.getCommandByName(commandName);

        if ( commandRef == null ) {
            return;
        }
        modes.add(new WidgetMode(commandRef, buttonGroupNames, catalogName));
        if ( activeIndex < 0 && commandRef.isEnabled() ) {
            setActiveMode(commandName);
        }
    }

    /// BORROW (return): element of `modes`, or null when there is no enabled mode.
    public WidgetMode getActiveMode()
    {
        return activeIndex < 0 ? null : modes.get(activeIndex);
    }

    /**
    @param commandName id of the command of the mode
    @return false, and no change, when there is no such mode or it is disabled
    */
    public boolean setActiveMode(String commandName)
    {
        int index = -1;
        for ( int i = 0; i < modes.size() && index < 0; i++ ) {
            if ( modes.get(i).getCommand().getId().equals(commandName) ) {
                index = i;
            }
        }
        if ( index < 0 || !modes.get(index).getCommand().isEnabled() ) {
            return false;
        }
        activeIndex = index;
        for ( int i = 0; i < modes.size(); i++ ) {
            modes.get(i).getCommand().setActive(i == index);
        }
        return true;
    }
}
