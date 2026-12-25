package vsdk.toolkit.gui.widget;

import java.util.ArrayList;

public class WidgetButtonGroup extends WidgetElement
{
    /// BORROW: commands of the `Widget` context; released with that widget.
    private final ArrayList<WidgetCommand> commands;
    private String name;

    private boolean showText;
    private boolean showIcons;
    private boolean showTitle;
    private int direction;

    public static final int HORIZONTAL = 1;
    public static final int VERTICAL = 2;

    /// BORROW: `parentRef`: kept in attribute `contextRef` (see its owner).
    public WidgetButtonGroup(Widget parentRef)
    {
        commands = new ArrayList<WidgetCommand>();
        contextRef = parentRef;
    }

    public void setShowText(boolean f)
    {
        showText = f;
    }

    public void setShowIcons(boolean f)
    {
        showIcons = f;
    }

    public void setTitle(boolean f)
    {
        showTitle = f;
    }

    public void setDirection(int d)
    {
        direction = d;
    }

    public int getDirection()
    {
        return direction;
    }

    public boolean isShowTextSet()
    {
        return showText;
    }

    public boolean isShowIconsSet()
    {
        return showIcons;
    }

    public boolean isShowTitleSet()
    {
        return showTitle;
    }

    public ArrayList<WidgetCommand> getCommands()
    {
        return commands;
    }

    public void setName(String n)
    {
        name = n;
    }

    public String getName()
    {
        return name;
    }

    public void addCommandByName(String commandName)
    {
        /// BORROW: result of `Widget.getCommandByName`; valid in this method.
        WidgetCommand commandRef = contextRef.getCommandByName(commandName);

        if ( commandRef != null ) {
            commands.add(commandRef);
        }
    }
}
