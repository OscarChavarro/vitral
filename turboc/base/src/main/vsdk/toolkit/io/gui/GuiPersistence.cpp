#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/lang/UnsupportedOperationException.h"
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalog.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalogCategory.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuElement.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/gui/widget/WidgetModePanel.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/**
turboc port note: reports the error that Java throws, as Turbo C++ 3.0 has
no exceptions; the import then gives null.
*/
static void reportError(const String& message)
{
    Logger::reportMessage("GuiPersistence", Logger::ERROR,
                          "importAquynzaGui", message);
}

/**
Reports the `ExceptionWidgetBadName` of Java.
@return false
*/
static BOOLEAN badName()
{
    ExceptionWidgetBadName error;
    reportError(error.toString());
    return FALSE;
}

/**
Reports the `OutOfMemoryError` of Java (`new` gives null in Turbo C++).
@return false
*/
static BOOLEAN outOfMemory()
{
    reportError("Out of memory");
    return FALSE;
}

/**
As Java's `text`, that gives null for an absent or null field.
@return false for an absent or null field; otherwise true, with its text in
the value
*/
/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
static BOOLEAN text(const JsonNode& node, const char* fieldNameRef, String& value)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* fieldRef = node.get(fieldNameRef);
    if ( fieldRef == NULL || fieldRef->isNull() ) {
        return FALSE;
    }
    value = fieldRef->asText();
    return TRUE;
}

/**
@return false (Java throws `ExceptionWidgetBadName`) for an absent, null or
empty field; otherwise true, with its text in the value
*/
/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
static BOOLEAN requiredText(const JsonNode& node, const char* fieldNameRef,
                            String& value)
{
    if ( !text(node, fieldNameRef, value) || value.length() == 0 ) {
        return badName();
    }
    return TRUE;
}

/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
static BOOLEAN booleanValue(const JsonNode& node, const char* fieldNameRef,
                  BOOLEAN defaultValue)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* valueRef = node.get(fieldNameRef);
    if ( valueRef == NULL || valueRef->isNull() ) {
        return defaultValue;
    }
    if ( valueRef->isBoolean() ) {
        return valueRef->asBoolean();
    }
    String text = valueRef->asText();
    return String("true").equalsIgnoreCase(text) ||
        String("on").equalsIgnoreCase(text);
}

static void reportUnreadableImage(const String& filename,
                           const String& reason)
{
    System::err.println(("Warning: could not read the image file \"" +
                               filename + "\".").c_str());
    System::err.println(reason.c_str());
}

/// BORROW: `commandRef`, `fieldNameRef`: valid during the call; never deleted here.
static void loadCommandImage(WidgetCommand* commandRef, const JsonNode& commandNode,
                      const char* fieldNameRef,
                      const String& globalDataPath,
                      BOOLEAN primary, BOOLEAN transparency)
{
    String filename;
    if ( !text(commandNode, fieldNameRef, filename) ) {
        return;
    }

    // C++ port note: the image readers give null, or an empty image, instead
    // of an exception for a file that can not be read
    String reason = "Image not recognized";
    try {
        File file((globalDataPath + "/" + filename).c_str());
        if ( transparency ) {
            /// OWN: deleted in this function, handed to `iconTransparency`, handed to
            /// `secondaryIconTransparency`.
            RGBImageUncompressed* mask = ImagePersistence::importRGB(file);
            if ( mask != NULL && mask->getXSize() > 0 ) {
                if ( primary ) {
                    commandRef->setIconTransparency(mask);
                }
                else {
                    commandRef->setSecondaryIconTransparency(mask);
                }
                return;
            }
            delete mask;
        }
        else {
            /// OWN: deleted in this function, handed to `icon`, handed to `secondaryIcon`.
            RGBAImageUncompressed* image = ImagePersistence::importRGBA(file);
            if ( image != NULL && image->getXSize() > 0 ) {
                if ( primary ) {
                    commandRef->setIcon(image);
                }
                else {
                    commandRef->setSecondaryIcon(image);
                }
                return;
            }
            delete image;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const Exception& e ) {
        reason = e.getMessage();
    }
#endif
    reportUnreadableImage(filename, reason);
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
static BOOLEAN importCommands(const JsonNode& commandNodes, Widget* contextRef,
                              const String& globalDataPath)
{
    if ( !commandNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < commandNodes.size(); i++ ) {
        const JsonNode& commandNode = commandNodes.path(i);
        // C++ port note: the id is read before the command is created, so
        // that none leaks when it is missing
        String id;
        if ( !requiredText(commandNode, "id", id) ) {
            return FALSE;
        }
        /// OWN: handed to list `commandList`.
        WidgetCommand* command = new WidgetCommand();
        if ( command == NULL ) {
            return outOfMemory();
        }
        // An absent name or brief (null in Java) is empty
        String name;
        String brief;
        text(commandNode, "name", name);
        text(commandNode, "brief", brief);
        command->setId(id);
        command->setName(name);
        command->setBrief(brief);
        String iconOutline;
        String shortcut;
        String disabledReason;
        text(commandNode, "iconOutline", iconOutline);
        text(commandNode, "shortcut", shortcut);
        text(commandNode, "disabledReason", disabledReason);
        command->setIconOutline(iconOutline);
        command->setShortcut(shortcut);
        command->setDisabledReason(disabledReason);

        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const JsonNode* helpRef = commandNode.get("help");
        if ( helpRef != NULL ) {
            if ( helpRef->isArray() ) {
                for ( long j = 0; j < helpRef->size(); j++ ) {
                    command->appendToHelp(helpRef->path(j).asText());
                }
            }
            else {
                command->setHelp(helpRef->asText());
            }
        }

        loadCommandImage(command, commandNode, "icon", globalDataPath, TRUE, FALSE);
        loadCommandImage(command, commandNode, "secondaryIcon", globalDataPath, FALSE, FALSE);
        loadCommandImage(command, commandNode, "iconTransparency", globalDataPath, TRUE, TRUE);
        loadCommandImage(command, commandNode, "secondaryIconTransparency", globalDataPath, FALSE, TRUE);
        command->applyTransparency();
        command->applySecondTransparency();

        contextRef->addCommand(command);
    }
    return TRUE;
}

/**
@return false if the variable can not be built (Java throws); otherwise
true, with the variable (null for an unknown type)
*/
/// BORROW: `builtVariableRef`: valid during the call; never deleted here.
static BOOLEAN buildVariable(const JsonNode& variableNode,
                             WidgetVariable** builtVariableRef)
{
    *builtVariableRef = NULL;
    String id;
    if ( !requiredText(variableNode, "id", id) ) {
        return FALSE;
    }
    String type;
    String range;
    String initialValue;
    BOOLEAN hasType = text(variableNode, "type", type);
    BOOLEAN hasRange = text(variableNode, "range", range);
    BOOLEAN hasInitialValue = text(variableNode, "initialValue", initialValue);

    /// OWN: deleted in this function when it is not valid; else handed to `builtVariableRef`.
    WidgetVariable* variable = NULL;
    BOOLEAN isBoolean = FALSE;
    if ( hasType && type.equalsIgnoreCase("double") ) {
        variable = new WidgetDoubleVariable();
    }
    else if ( hasType &&
              (type.equalsIgnoreCase("Vector3D") ||
               type.equalsIgnoreCase("Vector3Dd")) ) {
        variable = new WidgetVector3DVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("ColorRgb") ) {
        variable = new WidgetColorRgbVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("Integer") ) {
        variable = new WidgetIntegerVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("boolean") ) {
        variable = new WidgetBooleanVariable();
        isBoolean = TRUE;
    }
    else if ( hasType && type.equalsIgnoreCase("String") ) {
        variable = new WidgetStringVariable();
    }
    else {
        // An unknown type gives no variable
        return TRUE;
    }
    if ( variable == NULL ) {
        return outOfMemory();
    }

    variable->setName(id);
    if ( hasRange ) {
        if ( isBoolean ) {
            // turboc port note: the range of a boolean variable is fixed,
            // and Java throws when it is set
            delete variable;
            UnsupportedOperationException error("Not supported yet.");
            reportError(error.getMessage());
            return FALSE;
        }
        variable->setValidRange(range);
    }
    if ( hasInitialValue ) {
        variable->setInitialvalue(initialValue);
    }
    *builtVariableRef = variable;
    return TRUE;
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
static BOOLEAN importVariables(const JsonNode& variableNodes, Widget* contextRef)
{
    if ( !variableNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < variableNodes.size(); i++ ) {
        /// OWN: new variable of `buildVariable`, or null; handed to the context, whose destructor
        /// deletes it.
        WidgetVariable* variable;
        if ( !buildVariable(variableNodes.path(i), &variable) ) {
            return FALSE;
        }
        if ( variable != NULL ) {
            contextRef->addVariable(variable);
        }
    }
    return TRUE;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
/// OWN (return): new object; the caller gives it to a menu; deleted by the `Widget` context.
static WidgetMenuElement* buildMenuItem(const JsonNode& itemNode, Widget* contextRef)
{
    /// OWN: returned to the caller.
    WidgetMenuItem* item = new WidgetMenuItem(contextRef);
    if ( item == NULL ) {
        outOfMemory();
        return NULL;
    }
    String name;
    if ( text(itemNode, "name", name) ) {
        item->setName(name);
    }

    const JsonNode& modifiers = itemNode.path("modifiers");
    if ( modifiers.isArray() ) {
        for ( long i = 0; i < modifiers.size(); i++ ) {
            item->addModifier(modifiers.path(i).asText());
        }
    }

    return item;
}

/**
@return the menu, or null if it can not be built (Java throws)
*/
/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
/// OWN (return): new menu; the caller gives it to the context or to a parent menu; deleted by the
/// `Widget` context.
static WidgetMenu* buildMenu(const JsonNode& menuNode, Widget* contextRef,
                             BOOLEAN registerChildPopups)
{
    String name;
    if ( !requiredText(menuNode, "name", name) ) {
        return NULL;
    }
    /// OWN: handed to list `popupMenuList`, returned to the caller.
    WidgetMenu* menu = new WidgetMenu(contextRef);
    if ( menu == NULL ) {
        outOfMemory();
        return NULL;
    }
    menu->setName(name);

    const JsonNode& children = menuNode.path("children");
    if ( children.isArray() ) {
        for ( long i = 0; i < children.size(); i++ ) {
            const JsonNode& child = children.path(i);
            String type;
            BOOLEAN hasType = text(child, "type", type);
            /// OWN: handed to list `children`.
            WidgetMenuElement* element = NULL;
            if ( hasType && type.equals("menu") ) {
                /// OWN: handed to its parent menu, and maybe to the popups; the `Widget` context
                /// deletes it once.
                WidgetMenu* childMenu =
                    buildMenu(child, contextRef, registerChildPopups);
                if ( childMenu != NULL && registerChildPopups ) {
                    contextRef->addPopupMenu(childMenu);
                }
                element = childMenu;
            }
            else if ( hasType && type.equals("item") ) {
                element = buildMenuItem(child, contextRef);
            }
            else {
                continue;
            }
            if ( element == NULL ) {
                // The context, that is released, owns the menu and its
                // children
                contextRef->addPopupMenu(menu);
                return NULL;
            }
            menu->addChild(element);
        }
    }

    return menu;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
static BOOLEAN importMenubar(const JsonNode& menubarNode, Widget* contextRef)
{
    if ( menubarNode.isMissingNode() || menubarNode.isNull() ) {
        return TRUE;
    }
    /// OWN: new menu of `buildMenu`; handed to the context, whose destructor deletes it.
    WidgetMenu* menubar = buildMenu(menubarNode, contextRef, TRUE);
    if ( menubar == NULL ) {
        return FALSE;
    }
    contextRef->setMenubar(menubar);
    return TRUE;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
static BOOLEAN importPopups(const JsonNode& popupNodes, Widget* contextRef)
{
    if ( !popupNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < popupNodes.size(); i++ ) {
        /// OWN: new menu of `buildMenu`; handed to the context, whose destructor deletes it.
        WidgetMenu* popup = buildMenu(popupNodes.path(i), contextRef, TRUE);
        if ( popup == NULL ) {
            return FALSE;
        }
        contextRef->addPopupMenu(popup);
    }
    return TRUE;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
static BOOLEAN importButtonGroups(const JsonNode& buttonGroupNodes,
                                  Widget* contextRef)
{
    if ( !buttonGroupNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < buttonGroupNodes.size(); i++ ) {
        const JsonNode& buttonGroupNode = buttonGroupNodes.path(i);
        String name;
        if ( !requiredText(buttonGroupNode, "name", name) ) {
            return FALSE;
        }
        /// OWN: handed to list `buttonGroupList`.
        WidgetButtonGroup* group = new WidgetButtonGroup(contextRef);
        if ( group == NULL ) {
            return outOfMemory();
        }
        group->setName(name);
        group->setShowIcons(booleanValue(buttonGroupNode, "showIcons", FALSE));
        group->setShowText(booleanValue(buttonGroupNode, "showText", FALSE));
        group->setTitle(booleanValue(buttonGroupNode, "showTitle", FALSE));

        String direction;
        if ( text(buttonGroupNode, "direction", direction) &&
             direction.equals("horizontal") ) {
            group->setDirection(WidgetButtonGroup::HORIZONTAL);
        }
        else {
            group->setDirection(WidgetButtonGroup::VERTICAL);
        }

        const JsonNode& commands = buttonGroupNode.path("commands");
        if ( commands.isArray() ) {
            for ( long j = 0; j < commands.size(); j++ ) {
                group->addCommandByName(commands.path(j).asText());
            }
        }

        contextRef->addButtonGroup(group);
    }
    return TRUE;
}

static void addTextArray(const JsonNode& source,
                  ArrayList<String>& destination)
{
    if ( !source.isArray() ) {
        return;
    }
    for ( long i = 0; i < source.size(); i++ ) {
        destination.add(source.path(i).asText());
    }
}

/**
@return the dialog, or null if it can not be built (Java throws)
*/
/// BORROW: `contextRef`: valid during the call; never deleted here.
/// OWN (return): new dialog; the caller gives it to the context or to a parent dialog; deleted by
/// the `Widget` context.
static WidgetDialog* buildDialog(const JsonNode& dialogNode, Widget* contextRef)
{
    String id;
    if ( !requiredText(dialogNode, "id", id) ) {
        return NULL;
    }
    /// OWN: handed to list `dialogList`, returned to the caller.
    WidgetDialog* dialog = new WidgetDialog();
    if ( dialog == NULL ) {
        outOfMemory();
        return NULL;
    }
    // An absent name (null in Java) is empty
    String name;
    text(dialogNode, "name", name);
    dialog->setId(id);
    dialog->setName(name);
    dialog->setCollapsable(booleanValue(dialogNode, "collapsable", FALSE));

    String orientation;
    if ( text(dialogNode, "orientation", orientation) ) {
        if ( orientation.equals("horizontal") ) {
            dialog->setOrientation(WidgetDialog::ORIENTATION_HORIZONTAL);
        }
        else if ( orientation.equals("vertical") ) {
            dialog->setOrientation(WidgetDialog::ORIENTATION_VERTICAL);
        }
    }

    addTextArray(dialogNode.path("variables"), dialog->getPendingVariableNames());
    addTextArray(dialogNode.path("commands"), dialog->getPendingCommandNames());
    addTextArray(dialogNode.path("dialogRefs"), dialog->getPendingDialogRefNames());

    const JsonNode& children = dialogNode.path("dialogs");
    if ( children.isArray() ) {
        for ( long i = 0; i < children.size(); i++ ) {
            /// OWN: new dialog of `buildDialog`; handed to the children of `dialog`.
            WidgetDialog* child = buildDialog(children.path(i), contextRef);
            if ( child == NULL ) {
                // The context, that is released, owns the dialog and its
                // children
                contextRef->addDialog(dialog);
                return NULL;
            }
            dialog->getChildren().add(child);
        }
    }

    return dialog;
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
static BOOLEAN importDialogs(const JsonNode& dialogNodes, Widget* contextRef)
{
    if ( !dialogNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < dialogNodes.size(); i++ ) {
        /// OWN: new dialog of `buildDialog`; handed to the context, whose destructor deletes it.
        WidgetDialog* dialog = buildDialog(dialogNodes.path(i), contextRef);
        if ( dialog == NULL ) {
            return FALSE;
        }
        contextRef->addDialog(dialog);
    }
    return TRUE;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
static BOOLEAN importCatalogs(const JsonNode& catalogNodes, Widget* contextRef)
{
    if ( !catalogNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < catalogNodes.size(); i++ ) {
        const JsonNode& catalogNode = catalogNodes.path(i);
        String name;
        if ( !requiredText(catalogNode, "name", name) ) {
            return FALSE;
        }
        /// OWN: handed to list `catalogList`, whose widget deletes it if a category fails.
        WidgetCatalog* catalog = new WidgetCatalog(contextRef);
        if ( catalog == NULL ) {
            return outOfMemory();
        }
        catalog->setName(name);
        contextRef->addCatalog(catalog);
        double pageSize = catalogNode.path("pageSize").asDouble(Double::NaN);
        if ( Double::isFinite(pageSize) ) {
            catalog->setPageSize(catalogNode.path("pageSize").asInt());
        }

        const JsonNode& categories = catalogNode.path("categories");
        if ( !categories.isArray() ) {
            continue;
        }
        for ( long j = 0; j < categories.size(); j++ ) {
            const JsonNode& categoryNode = categories.path(j);
            String id;
            if ( !requiredText(categoryNode, "id", id) ) {
                return FALSE;
            }
            String categoryName = id;
            text(categoryNode, "name", categoryName);
            /// OWN: handed to `WidgetCatalog::addCategory`.
            WidgetCatalogCategory* category = new WidgetCatalogCategory(id, categoryName);
            if ( category == NULL ) {
                return outOfMemory();
            }
            ArrayList<String> names;
            addTextArray(categoryNode.path("commands"), names);
            for ( long k = 0; k < names.size(); k++ ) {
                /// BORROW: command of `contextRef`; valid in this function; never deleted here.
                WidgetCommand* commandRef = contextRef->getCommandByName(names.get(k));
                if ( commandRef != NULL ) {
                    category->addItem(commandRef);
                }
            }
            catalog->addCategory(category);
        }
    }
    return TRUE;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
static BOOLEAN importModePanels(const JsonNode& panelNodes, Widget* contextRef)
{
    if ( !panelNodes.isArray() ) {
        return TRUE;
    }

    for ( long i = 0; i < panelNodes.size(); i++ ) {
        const JsonNode& panelNode = panelNodes.path(i);
        String name;
        if ( !requiredText(panelNode, "name", name) ) {
            return FALSE;
        }
        /// OWN: handed to list `modePanelList`, whose widget deletes it if a mode fails.
        WidgetModePanel* panel = new WidgetModePanel(contextRef);
        if ( panel == NULL ) {
            return outOfMemory();
        }
        panel->setName(name);
        contextRef->addModePanel(panel);

        const JsonNode& modes = panelNode.path("modes");
        if ( !modes.isArray() ) {
            continue;
        }
        for ( long j = 0; j < modes.size(); j++ ) {
            const JsonNode& modeNode = modes.path(j);
            ArrayList<String> groups;
            String catalogName;
            addTextArray(modeNode.path("buttonGroups"), groups);
            text(modeNode, "catalog", catalogName);
            String commandName;
            if ( !requiredText(modeNode, "command", commandName) ) {
                return FALSE;
            }
            panel->addModeByName(commandName, groups, catalogName);
        }
    }
    return TRUE;
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
static void importMessages(const JsonNode& messagesNode, Widget* contextRef)
{
    if ( !messagesNode.isObject() ) {
        return;
    }

    // C++ port note: Jackson's `fields()` are its `fieldNames()` and their
    // values
    Iterator<String> fields = messagesNode.fieldNames();
    while ( fields.hasNext() ) {
        const String& field = fields.next();
        contextRef->addMessage(field, messagesNode.path(field).asText());
    }
}

Widget* GuiPersistence::importAquynzaGui(InputStream* sourceRef,
                                         const String& globalDataPath)
{
    ObjectMapper json;
    JsonNode root = json.readTree(sourceRef);
    if ( !json.getReadProblem().isEmpty() ) {
        reportError(json.getReadProblem());
        return NULL;
    }
    /// OWN: deleted in this function, handed to `contextRef`, returned to the caller.
    Widget* context = new Widget();
    if ( context == NULL ) {
        outOfMemory();
        return NULL;
    }

    // One section per statement: gcc 2.7.2 dies (internal compiler error)
    // on the String temporaries of a single condition
    const JsonNode &commands = root.path("commands");
    const JsonNode &variables = root.path("variables");
    const JsonNode &menubar = root.path("menubar");
    const JsonNode &popups = root.path("popups");
    const JsonNode &buttonGroups = root.path("buttonGroups");
    const JsonNode &dialogs = root.path("dialogs");
    const JsonNode &catalogs = root.path("catalogs");
    const JsonNode &modePanels = root.path("modePanels");
    const JsonNode &messages = root.path("messages");
    BOOLEAN imported = importCommands(commands, context, globalDataPath);
    if ( imported ) {
        imported = importVariables(variables, context);
    }
    if ( imported ) {
        imported = importMenubar(menubar, context);
    }
    if ( imported ) {
        imported = importPopups(popups, context);
    }
    if ( imported ) {
        imported = importButtonGroups(buttonGroups, context);
    }
    if ( imported ) {
        imported = importDialogs(dialogs, context);
    }
    if ( imported ) {
        imported = importCatalogs(catalogs, context);
    }
    if ( imported ) {
        imported = importModePanels(modePanels, context);
    }
    if ( !imported ) {
        delete context;
        return NULL;
    }
    importMessages(messages, context);

    return context;
}
