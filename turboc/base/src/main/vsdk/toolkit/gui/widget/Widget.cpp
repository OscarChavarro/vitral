#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalog.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetModePanel.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"


/// BORROW: `elementRef`: valid during the call; never deleted here.
static BOOLEAN containsElement(const ArrayList<WidgetElement*>& list,
                     const WidgetElement* elementRef)
{
    long i;
    for ( i = 0; i < list.size(); i++ ) {
        if ( list.get(i) == elementRef ) {
            return TRUE;
        }
    }
    return FALSE;
}

void Widget::ownElement(WidgetElement* element)
{
    if ( element == NULL || containsElement(ownedElements, element) ) {
        return;
    }
    ownedElements.add(element);

    /// BORROW: parameter `element`; valid in this function; never deleted here.
    WidgetMenu* menuRef = (element->instanceOf(WidgetMenu::CLASS) ? (WidgetMenu*)element : NULL);
    if ( menuRef != NULL ) {
        for ( long i = 0; i < menuRef->getChildren().size(); i++ ) {
            ownElement(menuRef->getChildren().get(i));
        }
    }
    /// BORROW: parameter `element`; valid in this function; never deleted here.
    WidgetDialog* dialogRef = (element->instanceOf(WidgetDialog::CLASS) ? (WidgetDialog*)element : NULL);
    if ( dialogRef != NULL ) {
        for ( long i = 0; i < dialogRef->getChildren().size(); i++ ) {
            ownElement(dialogRef->getChildren().get(i));
        }
    }
}

Widget::Widget() : menubarRef(NULL)
{
}

Widget::~Widget()
{
    for ( long i = 0; i < ownedElements.size(); i++ ) {
        delete ownedElements.get(i);
    }
}

ArrayList<WidgetDialog*>& Widget::getDialogList()
{
    return dialogList;
}

void Widget::setDialogList(const ArrayList<WidgetDialog*>& dialogList)
{
    for ( long i = 0; i < dialogList.size(); i++ ) {
        ownElement(dialogList.get(i));
    }
    this->dialogList = dialogList;
}

void Widget::addMessage(const String& id, const String& message)
{
    messagesTable.put(id, message);
}

String Widget::getMessage(const String& id) const
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const String* msgRef;

    msgRef = messagesTable.get(id);

    if ( msgRef == NULL ) {
        return id;
    }
    return *msgRef;
}

void Widget::setMenubar(WidgetMenu* m)
{
    ownElement(m);
    menubarRef = m;
}

WidgetMenu* Widget::getMenubar() const
{
    return menubarRef;
}

WidgetCommand* Widget::getCommandByName(const String& name) const
{
    /// BORROW: `candidateRef`; valid in this function; never deleted here.
    WidgetCommand* commandRef = NULL;
    /// BORROW: element of `commandList`; valid in this function; never deleted here.
    WidgetCommand* candidateRef;
    int i;

    for ( i = 0; i < commandList.size(); i++ ) {
        candidateRef = commandList.get(i);
        if ( candidateRef->getId().equals(name) ) {
            commandRef = candidateRef;
            break;
        }
    }
    return commandRef;
}

WidgetButtonGroup* Widget::getButtonGroup(const String& name) const
{
    /// BORROW: `candidateRef`; valid in this function; never deleted here.
    WidgetButtonGroup* groupRef = NULL;
    /// BORROW: element of `buttonGroupList`; valid in this function; never deleted here.
    WidgetButtonGroup* candidateRef;
    int i;

    for ( i = 0; i < buttonGroupList.size(); i++ ) {
        candidateRef = buttonGroupList.get(i);
        if ( candidateRef->getName().equals(name) ) {
            groupRef = candidateRef;
            break;
        }
    }
    return groupRef;
}

WidgetMenu* Widget::getPopup(const String& name) const
{
    /// BORROW: `candidateRef`; valid in this function; never deleted here.
    WidgetMenu* menuRef = NULL;
    /// BORROW: element of `popupMenuList`; valid in this function; never deleted here.
    WidgetMenu* candidateRef;

    int i;
    for ( i = 0; i < popupMenuList.size(); i++ ) {
        candidateRef = popupMenuList.get(i);
        if ( candidateRef->getName().equals(name) ) {
            menuRef = candidateRef;
            break;
        }
    }
    return menuRef;
}

void Widget::addPopupMenu(WidgetMenu* p)
{
    ownElement(p);
    popupMenuList.add(p);
}

void Widget::addCommand(WidgetCommand* c)
{
    ownElement(c);
    commandList.add(c);
}

void Widget::addButtonGroup(WidgetButtonGroup* b)
{
    ownElement(b);
    buttonGroupList.add(b);
}

const ArrayList<WidgetCommand*>& Widget::getCommandList() const
{
    return commandList;
}

void Widget::addCatalog(WidgetCatalog* catalog)
{
    ownElement(catalog);
    catalogList.add(catalog);
}

WidgetCatalog* Widget::getCatalog(const String& name) const
{
    for ( long i = 0; i < catalogList.size(); i++ ) {
        if ( name.equals(catalogList.get(i)->getName()) ) {
            return catalogList.get(i);
        }
    }
    return NULL;
}

void Widget::addModePanel(WidgetModePanel* panel)
{
    ownElement(panel);
    modePanelList.add(panel);
}

WidgetModePanel* Widget::getModePanel(const String& name) const
{
    for ( long i = 0; i < modePanelList.size(); i++ ) {
        if ( name.equals(modePanelList.get(i)->getName()) ) {
            return modePanelList.get(i);
        }
    }
    return NULL;
}

void Widget::addDialog(WidgetDialog* dialog)
{
    ownElement(dialog);
    dialogList.add(dialog);
}

WidgetDialog* Widget::getDialogById(const String& id) const
{
    for ( long i = 0; i < dialogList.size(); i++ ) {
        /// BORROW: element of `dialogList`; valid in this function; never deleted here.
        WidgetDialog* dialogRef = dialogList.get(i);
        if ( dialogRef != NULL && id.equals(dialogRef->getId()) ) {
            return dialogRef;
        }
    }
    return NULL;
}

void Widget::addVariable(WidgetVariable* variable)
{
    ownElement(variable);
    variableList.add(variable);
}

WidgetVariable* Widget::getVariableByName(const String& name) const
{
    int i;
    for ( i = 0; i < variableList.size(); i++ ) {
        if ( variableList.get(i)->getName().equals(name) ) {
            return variableList.get(i);
        }
    }
    return NULL;
}

String Widget::toString() const
{
    String msg = "= Widget report =========================================================\n";
    msg = msg + "Widget cache structure contains " +
        String::valueOf((long)popupMenuList.size()) +
        " popup submenu structures registered\n";
    msg = msg + "Widget cache structure contains " +
        String::valueOf((long)commandList.size()) +
        " commands registered\n";

    int i;
    for ( i = 0; i < commandList.size(); i++ ) {
        msg = msg + commandList.get(i)->toString();
    }

    if ( menubarRef == NULL ) {
        msg = msg + "There is NO menubar!";
    }
    else {
        msg = msg + "There is a menubar active, called \"" +
            menubarRef->getName() + "\"\n";
        msg = msg + "Dumping menubar tree structure...\n";
        msg = msg + menubarRef->toString();
    }

    //-----------------------------------------------------------------------
    for ( i = 0; i < dialogList.size(); i++ ) {
        msg = msg + dialogList.get(i)->toString();
    }

    for ( i = 0; i < variableList.size(); i++ ) {
        msg = msg + variableList.get(i)->toString();
    }
    //-----------------------------------------------------------------------
    msg = msg + "===========================================================================\n";

    return msg;
}

const Class Widget::CLASS = { "Widget", &PresentationElement::CLASS };

const Class *
Widget::getClass() const
{
    return &CLASS;
}
