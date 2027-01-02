#ifndef __WIDGET__
#define __WIDGET__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/gui/PresentationElement.h"

class WidgetButtonGroup;
class WidgetCatalog;
class WidgetCommand;
class WidgetDialog;
class WidgetElement;
class WidgetMenu;
class WidgetModePanel;
class WidgetVariable;

/**
In order to understand this class, the following concepts must be taken into
account: - WidgetVariable - WidgetCommand - Reflection (introspection) design
pattern - Menubars, buttons bars, and other are based upon WidgetCommands -
Dialogs are based upon WidgetVariables and WidgetCommands - Dialogs and menus are
hierarchical

C++ port note: a Widget is the arena of its elements (commands, variables,
button groups, dialogs, menus and the children of both). Each element is
registered once in `ownedElements` when it is given to the widget, with the
children it has then, and it lives until the widget is deleted, even if it is
replaced. The other lists, the menu bar and the children of menus and dialogs
only refer to them.
*/
class Widget : public PresentationElement {
private:
    /// OWN: every element of this widget, once; elements deleted in `Widget::~Widget`.
    java::ArrayList<WidgetElement*> ownedElements;

    // Basic / fundamental / atomic elements
    /// ARENA: elements of `ownedElements`; never deleted through this list.
    java::ArrayList<WidgetCommand*> commandList;
    /// ARENA: elements of `ownedElements`; never deleted through this list.
    java::ArrayList<WidgetVariable*> variableList;
    java::HashMap<java::String, java::String> messagesTable;
    // Composite elements
    /// ARENA: element of `ownedElements`, or null; never deleted through this pointer.
    WidgetMenu* menubarRef;
    /// ARENA: elements of `ownedElements`; never deleted through this list. They can also be
    /// children of another menu.
    java::ArrayList<WidgetMenu*> popupMenuList;
    /// ARENA: elements of `ownedElements`; never deleted through this list.
    java::ArrayList<WidgetButtonGroup*> buttonGroupList;
    /// ARENA: elements of `ownedElements`; never deleted through this list. They can also be
    /// children of another dialog.
    java::ArrayList<WidgetDialog*> dialogList;
    /// ARENA: elements of `ownedElements`; never deleted through this list.
    java::ArrayList<WidgetCatalog*> catalogList;
    /// ARENA: elements of `ownedElements`; never deleted through this list.
    java::ArrayList<WidgetModePanel*> modePanelList;

    Widget(const Widget& other);
    Widget& operator=(const Widget& other);

public:
    Widget();
    virtual ~Widget();

    /**
    Takes the ownership of an element and of the children it has now (nothing
    when it is null or this widget owns it already). The methods that add an
    element call it; a child that is added later to a menu or to a dialog of
    this widget has to be given with it.
    */
    /// OWN: `element`: ownership passes to `ownedElements`; deleted in the destructor.
    void ownElement(WidgetElement* element);

    java::ArrayList<WidgetDialog*>& getDialogList();
    /**
    Replaces the list of dialogs. The widget owns the new ones, and still
    owns the previous ones until its end.
    */
    void setDialogList(const java::ArrayList<WidgetDialog*>& dialogList);
    void addMessage(const java::String& id, const java::String& message);

    /**
    @param id message identifier
    @return registered message, or the id itself if it has no message
    */
    java::String getMessage(const java::String& id) const;
    /// OWN: `m`: ownership passes to this widget; deleted in the destructor, as the previous menu
    /// bar.
    void setMenubar(WidgetMenu* m);
    /// BORROW (return): attribute `menubarRef`; never deleted by the caller.
    WidgetMenu* getMenubar() const;
    /// BORROW (return): command of `commandList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetCommand* getCommandByName(const java::String& name) const;
    /// BORROW (return): group of `buttonGroupList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetButtonGroup* getButtonGroup(const java::String& name) const;
    /// BORROW (return): menu of `popupMenuList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetMenu* getPopup(const java::String& name) const;
    /// OWN: `p`: ownership passes to this widget; deleted in the destructor.
    void addPopupMenu(WidgetMenu* p);
    /// OWN: `c`: ownership passes to this widget; deleted in the destructor.
    void addCommand(WidgetCommand* c);
    /// OWN: `b`: ownership passes to this widget; deleted in the destructor.
    void addButtonGroup(WidgetButtonGroup* b);
    const java::ArrayList<WidgetCommand*>& getCommandList() const;
    /// OWN: `catalog`: ownership passes to this widget; deleted in the destructor.
    void addCatalog(WidgetCatalog* catalog);
    /// BORROW (return): catalog of `catalogList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetCatalog* getCatalog(const java::String& name) const;
    /// OWN: `panel`: ownership passes to this widget; deleted in the destructor.
    void addModePanel(WidgetModePanel* panel);
    /// BORROW (return): panel of `modePanelList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetModePanel* getModePanel(const java::String& name) const;
    /// OWN: `dialog`: ownership passes to this widget; deleted in the destructor.
    void addDialog(WidgetDialog* dialog);

    /**
    @return the dialog with the given identifier, or null
    */
    /// BORROW (return): dialog of `dialogList`, or null; owned by this widget; never deleted by the
    /// caller.
    WidgetDialog* getDialogById(const java::String& id) const;
    /// OWN: `variable`: ownership passes to this widget; deleted in the destructor.
    void addVariable(WidgetVariable* variable);
    /// BORROW (return): variable of `variableList`, or null; owned by this widget; never deleted by
    /// the caller.
    WidgetVariable* getVariableByName(const java::String& name) const;
    java::String toString() const;
};

#endif
