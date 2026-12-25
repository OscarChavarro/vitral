package vsdk.toolkit.gui.widget;

import java.util.ArrayList;

public class WidgetMenu extends WidgetMenuElement{
    /// ARENA: nodes of the menu tree of the `Widget` that holds this menu; released with that
    /// widget.
    private ArrayList <WidgetMenuElement> children;
    private String name;
    private char mnemonic;
    private String accelerator;

    /// BORROW: `cRef`: kept in attribute `contextRef` (see its owner).
    public WidgetMenu(Widget cRef)
    {
        contextRef = cRef;
        children = new ArrayList<WidgetMenuElement>();
        name = null;
    }

    public ArrayList <WidgetMenuElement> getChildren()
    {
        return children;
    }

    public void setName(String n)
    {
        name = processSimplifiedName(n);
        mnemonic = processMnemonic(n);
        accelerator = processAccelerator(n);
    }

    /// ARENA: `iRef`: added to `children`; released with the widget that holds this menu.
    public void addChild(WidgetMenuElement iRef)
    {
        children.add(iRef);
    }

    @Override
    public String toString(int level)
    {
        String leadingSpace = indentation(level);
        String msg = leadingSpace + "Menu \"" + name + "\"\n";

        int i;

        for ( i = 0; i < children.size(); i++ ) {
            msg = msg + (children.get(i)).toString(level+1);
        }

        return msg;
    }

    @Override
    public String toString()
    {
        return toString(0);
    }

    public String getName()
    {
        return name;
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
