package vsdk.toolkit.gui.widget;

public class WidgetMenuItem extends WidgetMenuElement
{
    private String name;
    private String commandName;
    private boolean isSeparatorFlag;
    private boolean isGrayedFlag;
    private boolean isCheckableFlag;
    private boolean isCheckedFlag;
    private char mnemonic;
    private String accelerator;

    public boolean isSeparator()
    {
        return isSeparatorFlag;
    }

    /// BORROW: `cRef`: kept in attribute `contextRef` (see its owner).
    public WidgetMenuItem(Widget cRef)
    {
        contextRef = cRef;
        name = null;
        commandName = null;
        isSeparatorFlag = false;
        mnemonic = 0;
    }

    public void setName(String n)
    {
        name = processSimplifiedName(n);
        mnemonic = processMnemonic(n);
        accelerator = processAccelerator(n);
    }

    public String getName()
    {
        if ( name == null ) return "No Name";
        return name;
    }

    public String getCommandName()
    {
        if ( commandName == null ) return "IDC_NO_COMMAND";
        return commandName;
    }

    public void setCommandName(String a)
    {
        commandName = a;
    }

    /**
    Applies a modifier of the item: CHECKED (a check box, marked), UNCHECKED
    (a check box, not marked), GRAYED (disabled), SEPARATOR, or else the name
    of its command.
    */
    public void addModifier(String m)
    {
        if ( m.equals("CHECKED") ) {
            isCheckableFlag = true;
            isCheckedFlag = true;
        }
        else if ( m.equals("GRAYED") ) {
            isGrayedFlag = true;
        }
        else if ( m.equals("UNCHECKED") ) {
            isCheckableFlag = true;
        }
        else if ( m.equals("SEPARATOR") ) {
            isSeparatorFlag = true;
        }
        else {
            setCommandName(m);
        }
    }

    public boolean isGrayed()
    {
        return isGrayedFlag;
    }

    public boolean isCheckable()
    {
        return isCheckableFlag;
    }

    public boolean isChecked()
    {
        return isCheckedFlag;
    }

    @Override
    public String toString(int level)
    {
        String leadingSpace = indentation(level);
        String msg = leadingSpace + " - MenuItem ";

        if ( isSeparatorFlag ) {
            msg = msg + "--- SEPARATOR ---";
        }
        else {
            msg = msg + "\"" + name + "\"";
        }

        msg = msg + "\n";

        return msg;
    }

    @Override
    public String toString()
    {
        return toString(0);
    }

    /**
    @return the accelerator of the name, as "Ctrl+O", or null if it has none
    */
    public String getAccelerator()
    {
        return accelerator;
    }

    public char getMnemonic()
    {
        return mnemonic;
    }

}
