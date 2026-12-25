package vsdk.toolkit.gui.widget;

// Java classes
import java.util.ArrayList;
import java.util.HashMap;

// VSDK classes
import vsdk.toolkit.gui.PresentationElement;
import vsdk.toolkit.gui.widget.variable.WidgetVariable;

/**
In order to understand this class, the following concepts must be taken into
account: - WidgetVariable - WidgetCommand - Reflection (introspection) design
pattern - Menubars, buttons bars, and other are based upon WidgetCommands -
Dialogs are based upon WidgetVariables and WidgetCommands - Dialogs and menus are
hierarchical
*/
public class Widget extends PresentationElement {
    // Basic / fundamental / atomic elements

    /// ARENA: elements of this widget, which live as long as it.
    private ArrayList<WidgetCommand> commandList;
    /// ARENA: elements of this widget, which live as long as it.
    private ArrayList<WidgetVariable> variableList;
    private HashMap<String, String> messagesTable;
    // Composite elements
    /// ARENA: element of this widget, or null; it lives as long as the widget.
    private WidgetMenu menubarRef;
    /// ARENA: elements of this widget, which live as long as it. They can also be children of
    /// another menu.
    private ArrayList<WidgetMenu> popupMenuList;
    /// ARENA: elements of this widget, which live as long as it.
    private ArrayList<WidgetButtonGroup> buttonGroupList;
    /// ARENA: elements of this widget, which live as long as it. They can also be children of
    /// another dialog.
    private ArrayList<WidgetDialog> dialogList;

    public ArrayList<WidgetDialog> getDialogList() {
        return dialogList;
    }

    public void setDialogList(ArrayList<WidgetDialog> dialogList) {
        this.dialogList = dialogList;
    }

    public Widget() {
        menubarRef = null;
        popupMenuList = new ArrayList<WidgetMenu>();
        commandList = new ArrayList<WidgetCommand>();
        buttonGroupList = new ArrayList<WidgetButtonGroup>();
        messagesTable = new HashMap<String, String>();
        /*
         * TODO variableList should be hashMap
         */
        variableList = new ArrayList<WidgetVariable>();
        dialogList = new ArrayList<WidgetDialog>();
    }

    public void addMessage(String id, String message) {
        messagesTable.put(id, message);
    }

    public String getMessage(String id) {
        String msg;

        msg = messagesTable.get(id);

        if (msg == null) {
            return id;
        }
        return msg;
    }

    /// OWN: `m`: ownership passes to this widget; released with it, as the previous
    /// menu bar.
    public void setMenubar(WidgetMenu m) {
        menubarRef = m;
    }

    /// BORROW (return): attribute `menubarRef`.
    public WidgetMenu getMenubar() {
        return menubarRef;
    }

    /// BORROW (return): command of `commandList`, or null; owned by this widget.
    public WidgetCommand getCommandByName(String name) {
        /// BORROW: `candidateRef`; valid in this method.
        WidgetCommand commandRef = null;
        /// BORROW: element of `commandList`; valid in this method.
        WidgetCommand candidateRef;
        int i;

        for (i = 0; i < commandList.size(); i++) {
            candidateRef = commandList.get(i);
            if (candidateRef.getId().equals(name)) {
                commandRef = candidateRef;
                break;
            }
        }
        return commandRef;
    }

    /// BORROW (return): group of `buttonGroupList`, or null; owned by this widget.
    public WidgetButtonGroup getButtonGroup(String name)
    {
        if (name == null) {
            return null;
        }

        /// BORROW: `groupRef`: `candidateRef`; valid in this method.
        /// BORROW: `candidateRef`: element of `buttonGroupList`; valid in this method.
        WidgetButtonGroup groupRef = null, candidateRef;
        int i;

        for (i = 0; i < buttonGroupList.size(); i++) {
            candidateRef = buttonGroupList.get(i);
            if ( candidateRef.getName().equals(name) ) {
                groupRef = candidateRef;
                break;
            }
        }
        return groupRef;
    }

    /// BORROW (return): menu of `popupMenuList`, or null; owned by this widget.
    public WidgetMenu getPopup(String name) {
        /// BORROW: `candidateRef`; valid in this method.
        WidgetMenu menuRef = null;
        /// BORROW: element of `popupMenuList`; valid in this method.
        WidgetMenu candidateRef;

        int i;
        for (i = 0; i < popupMenuList.size(); i++) {
            candidateRef = popupMenuList.get(i);
            if (candidateRef.getName().equals(name)) {
                menuRef = candidateRef;
                break;
            }
        }
        return menuRef;
    }

    /// OWN: `p`: ownership passes to this widget; released with it.
    public void addPopupMenu(WidgetMenu p) {
        popupMenuList.add(p);
    }

    /// OWN: `c`: ownership passes to this widget; released with it.
    public void addCommand(WidgetCommand c) {
        commandList.add(c);
    }

    /// OWN: `b`: ownership passes to this widget; released with it.
    public void addButtonGroup(WidgetButtonGroup b) {
        buttonGroupList.add(b);
    }

    /// OWN: `dialog`: ownership passes to this widget; released with it.
    public void addDialog(WidgetDialog dialog) {
        dialogList.add(dialog);
    }

    /// BORROW (return): dialog of `dialogList`, or null; owned by this widget.
    public WidgetDialog getDialogById(String id) {
        /// BORROW: element of `dialogList`; valid in this method.
        for (WidgetDialog dialogRef : dialogList) {
            if (id.equals(dialogRef.getId())) return dialogRef;
        }
        return null;
    }

    /// OWN: `variable`: ownership passes to this widget; released with it.
    public void addVariable(WidgetVariable variable) {
        variableList.add(variable);
    }

    /// BORROW (return): variable of `variableList`, or null; owned by this widget.
    public WidgetVariable getVariableByName(String name){
        int i;
        for(i = 0; i < variableList.size(); i++){
            if(variableList.get(i).getName().equals(name)){
                return variableList.get(i);
            }
        }
        return null;
    }

    @Override
    public String toString() {
        String msg = "= Widget report =========================================================\n";
        msg = msg + "Widget cache structure contains " + popupMenuList.size()
                + " popup submenu structures registered\n";
        msg = msg + "Widget cache structure contains " + commandList.size()
                + " commands registered\n";

        int i;
        /// BORROW: element of `commandList`; valid in this method.
        WidgetCommand commandRef;
        for (i = 0; i < commandList.size(); i++) {
            commandRef = commandList.get(i);
            msg = msg + commandRef;
        }

        if (menubarRef == null) {
            msg = msg + "There is NO menubar!";
        } else {
            msg = msg + "There is a menubar active, called \"" + menubarRef.getName() + "\"\n";
            msg = msg + "Dumping menubar tree structure...\n";
            msg = msg + menubarRef;
        }

        /**
         * TODO print lists of WidgetDialogs and variables pending
         */

        //-----------------------------------------------------------------------------------
        /// BORROW: element of `dialogList`; valid in this method.
        WidgetDialog dialogRef;
        for (i = 0; i < dialogList.size(); i++) {
            dialogRef = dialogList.get(i);
            msg = msg + dialogRef.toString();
        }

        /// BORROW: element of `variableList`; valid in this method.
        WidgetVariable variableRef;
        for (i = 0; i < variableList.size(); i++) {
            variableRef = variableList.get(i);
            msg = msg + variableRef.toString();
        }
        //-----------------------------------------------------------------------------------
        msg = msg + "===========================================================================\n";

        return msg;
    }
}
