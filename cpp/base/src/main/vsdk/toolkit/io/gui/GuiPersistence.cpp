#include "java/io/File.h"
#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "jackson/core/JsonProcessingException.h"
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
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

using jackson::databind::JsonNode;
using jackson::databind::ObjectMapper;

namespace {


/**
As Java's `text`, that gives null for an absent or null field.
@return false for an absent or null field; otherwise true, with its text in
the value
*/
/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
bool text(const JsonNode& node, const char* fieldNameRef, java::String& value)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* fieldRef = node.get(fieldNameRef);
    if ( fieldRef == nullptr || fieldRef->isNull() ) {
        return false;
    }
    value = fieldRef->asText();
    return true;
}

/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
java::String requiredText(const JsonNode& node, const char* fieldNameRef)
{
    java::String value;
    if ( !text(node, fieldNameRef, value) || value.length() == 0 ) {
        throw ExceptionWidgetBadName();
    }
    return value;
}

/// BORROW: `fieldNameRef`: valid during the call; never deleted here.
bool booleanValue(const JsonNode& node, const char* fieldNameRef,
                  bool defaultValue)
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* valueRef = node.get(fieldNameRef);
    if ( valueRef == nullptr || valueRef->isNull() ) {
        return defaultValue;
    }
    if ( valueRef->isBoolean() ) {
        return valueRef->asBoolean();
    }
    java::String text = valueRef->asText();
    return java::String("true").equalsIgnoreCase(text) ||
        java::String("on").equalsIgnoreCase(text);
}

void reportUnreadableImage(const java::String& filename,
                           const java::String& reason)
{
    java::System::err.println(("Warning: could not read the image file \"" +
                               filename + "\".").c_str());
    java::System::err.println(reason.c_str());
}

/// BORROW: `commandRef`, `fieldNameRef`: valid during the call; never deleted here.
void loadCommandImage(WidgetCommand* commandRef, const JsonNode& commandNode,
                      const char* fieldNameRef,
                      const java::String& globalDataPath,
                      bool primary, bool transparency)
{
    java::String filename;
    if ( !text(commandNode, fieldNameRef, filename) ) {
        return;
    }

    // C++ port note: the image readers give null, or an empty image, instead
    // of an exception for a file that can not be read
    java::String reason = "Image not recognized";
    try {
        java::File file((globalDataPath + "/" + filename).c_str());
        if ( transparency ) {
            /// OWN: deleted in this function, handed to `iconTransparency`, handed to
            /// `secondaryIconTransparency`.
            RGBImageUncompressed* mask = ImagePersistence::importRGB(file);
            if ( mask != nullptr && mask->getXSize() > 0 ) {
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
            if ( image != nullptr && image->getXSize() > 0 ) {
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
    catch ( const java::Exception& e ) {
        reason = e.getMessage();
    }
    reportUnreadableImage(filename, reason);
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
void importCommands(const JsonNode& commandNodes, Widget* contextRef,
                    const java::String& globalDataPath)
{
    if ( !commandNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < commandNodes.size(); i++ ) {
        const JsonNode& commandNode = commandNodes.path(i);
        // C++ port note: the id is read before the command is created, so
        // that none leaks when it is missing
        java::String id = requiredText(commandNode, "id");
        /// OWN: handed to list `commandList`.
        WidgetCommand* command = new WidgetCommand();
        // An absent name or brief (null in Java) is empty
        java::String name;
        java::String brief;
        text(commandNode, "name", name);
        text(commandNode, "brief", brief);
        command->setId(id);
        command->setName(name);
        command->setBrief(brief);
        java::String iconOutline;
        java::String shortcut;
        java::String disabledReason;
        text(commandNode, "iconOutline", iconOutline);
        text(commandNode, "shortcut", shortcut);
        text(commandNode, "disabledReason", disabledReason);
        command->setIconOutline(iconOutline);
        command->setShortcut(shortcut);
        command->setDisabledReason(disabledReason);

        /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
        const JsonNode* helpRef = commandNode.get("help");
        if ( helpRef != nullptr ) {
            if ( helpRef->isArray() ) {
                for ( long j = 0; j < helpRef->size(); j++ ) {
                    command->appendToHelp(helpRef->path(j).asText());
                }
            }
            else {
                command->setHelp(helpRef->asText());
            }
        }

        loadCommandImage(command, commandNode, "icon", globalDataPath, true, false);
        loadCommandImage(command, commandNode, "secondaryIcon", globalDataPath, false, false);
        loadCommandImage(command, commandNode, "iconTransparency", globalDataPath, true, true);
        loadCommandImage(command, commandNode, "secondaryIconTransparency", globalDataPath, false, true);
        command->applyTransparency();
        command->applySecondTransparency();

        contextRef->addCommand(command);
    }
}

/// OWN (return): new object, or null for an unknown type; the caller gives it to the context, which
/// deletes it.
WidgetVariable* buildVariable(const JsonNode& variableNode)
{
    java::String id = requiredText(variableNode, "id");
    java::String type;
    java::String range;
    java::String initialValue;
    bool hasType = text(variableNode, "type", type);
    bool hasRange = text(variableNode, "range", range);
    bool hasInitialValue = text(variableNode, "initialValue", initialValue);

    /// OWN: deleted in this function, returned to the caller.
    WidgetVariable* variable = nullptr;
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
    }
    else if ( hasType && type.equalsIgnoreCase("String") ) {
        variable = new WidgetStringVariable();
    }

    if ( variable == nullptr ) {
        return nullptr;
    }

    variable->setName(id);
    try {
        if ( hasRange ) {
            variable->setValidRange(range);
        }
    }
    catch ( ... ) {
        delete variable;
        throw;
    }
    if ( hasInitialValue ) {
        variable->setInitialvalue(initialValue);
    }
    return variable;
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
void importVariables(const JsonNode& variableNodes, Widget* contextRef)
{
    if ( !variableNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < variableNodes.size(); i++ ) {
        /// OWN: handed to list `variableList`.
        WidgetVariable* variable = buildVariable(variableNodes.path(i));
        if ( variable != nullptr ) {
            contextRef->addVariable(variable);
        }
    }
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
/// OWN (return): new object; the caller gives it to a menu; deleted by the `Widget` context.
WidgetMenuElement* buildMenuItem(const JsonNode& itemNode, Widget* contextRef)
{
    /// OWN: returned to the caller.
    WidgetMenuItem* item = new WidgetMenuItem(contextRef);
    java::String name;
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

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
/// OWN (return): new menu; the caller gives it to the context or to a parent menu; deleted by the
/// `Widget` context.
WidgetMenu* buildMenu(const JsonNode& menuNode, Widget* contextRef,
                      bool registerChildPopups)
{
    java::String name = requiredText(menuNode, "name");
    /// OWN: handed to list `popupMenuList`, returned to the caller.
    WidgetMenu* menu = new WidgetMenu(contextRef);
    menu->setName(name);

    const JsonNode& children = menuNode.path("children");
    try {
        if ( children.isArray() ) {
            for ( long i = 0; i < children.size(); i++ ) {
                const JsonNode& child = children.path(i);
                java::String type;
                bool hasType = text(child, "type", type);
                if ( hasType && type.equals("menu") ) {
                    /// OWN: handed to its parent menu, and maybe to the popups; the `Widget`
                    /// context deletes it once.
                    WidgetMenu* childMenu =
                        buildMenu(child, contextRef, registerChildPopups);
                    if ( registerChildPopups ) {
                        contextRef->addPopupMenu(childMenu);
                    }
                    menu->addChild(childMenu);
                }
                else if ( hasType && type.equals("item") ) {
                    menu->addChild(buildMenuItem(child, contextRef));
                }
            }
        }
    }
    catch ( ... ) {
        // The context, that is released, owns the menu and its children
        contextRef->addPopupMenu(menu);
        throw;
    }

    return menu;
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
void importMenubar(const JsonNode& menubarNode, Widget* contextRef)
{
    if ( menubarNode.isMissingNode() || menubarNode.isNull() ) {
        return;
    }
    contextRef->setMenubar(buildMenu(menubarNode, contextRef, true));
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
void importPopups(const JsonNode& popupNodes, Widget* contextRef)
{
    if ( !popupNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < popupNodes.size(); i++ ) {
        contextRef->addPopupMenu(buildMenu(popupNodes.path(i), contextRef, true));
    }
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
void importButtonGroups(const JsonNode& buttonGroupNodes, Widget* contextRef)
{
    if ( !buttonGroupNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < buttonGroupNodes.size(); i++ ) {
        const JsonNode& buttonGroupNode = buttonGroupNodes.path(i);
        java::String name = requiredText(buttonGroupNode, "name");
        /// OWN: handed to list `buttonGroupList`.
        WidgetButtonGroup* group = new WidgetButtonGroup(contextRef);
        group->setName(name);
        group->setShowIcons(booleanValue(buttonGroupNode, "showIcons", false));
        group->setShowText(booleanValue(buttonGroupNode, "showText", false));
        group->setTitle(booleanValue(buttonGroupNode, "showTitle", false));

        java::String direction;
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
}

void addTextArray(const JsonNode& source,
                  java::ArrayList<java::String>& destination)
{
    if ( !source.isArray() ) {
        return;
    }
    for ( long i = 0; i < source.size(); i++ ) {
        destination.add(source.path(i).asText());
    }
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
/// OWN (return): new dialog; the caller gives it to the context or to a parent dialog; deleted by
/// the `Widget` context.
WidgetDialog* buildDialog(const JsonNode& dialogNode, Widget* contextRef)
{
    java::String id = requiredText(dialogNode, "id");
    /// OWN: handed to list `dialogList`, returned to the caller.
    WidgetDialog* dialog = new WidgetDialog();
    // An absent name (null in Java) is empty
    java::String name;
    text(dialogNode, "name", name);
    dialog->setId(id);
    dialog->setName(name);
    dialog->setCollapsable(booleanValue(dialogNode, "collapsable", false));

    java::String orientation;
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
    try {
        if ( children.isArray() ) {
            for ( long i = 0; i < children.size(); i++ ) {
                dialog->getChildren().add(buildDialog(children.path(i), contextRef));
            }
        }
    }
    catch ( ... ) {
        // The context, that is released, owns the dialog and its children
        contextRef->addDialog(dialog);
        throw;
    }

    return dialog;
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
void importDialogs(const JsonNode& dialogNodes, Widget* contextRef)
{
    if ( !dialogNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < dialogNodes.size(); i++ ) {
        contextRef->addDialog(buildDialog(dialogNodes.path(i), contextRef));
    }
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
void importCatalogs(const JsonNode& catalogNodes, Widget* contextRef)
{
    if ( !catalogNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < catalogNodes.size(); i++ ) {
        const JsonNode& catalogNode = catalogNodes.path(i);
        java::String name = requiredText(catalogNode, "name");
        /// OWN: handed to list `catalogList`, whose widget deletes it if a category fails.
        WidgetCatalog* catalog = new WidgetCatalog(contextRef);
        catalog->setName(name);
        contextRef->addCatalog(catalog);
        double pageSize = catalogNode.path("pageSize").asDouble(java::Double::NaN);
        if ( java::Double::isFinite(pageSize) ) {
            catalog->setPageSize(catalogNode.path("pageSize").asInt());
        }

        const JsonNode& categories = catalogNode.path("categories");
        if ( !categories.isArray() ) {
            continue;
        }
        for ( long j = 0; j < categories.size(); j++ ) {
            const JsonNode& categoryNode = categories.path(j);
            java::String id = requiredText(categoryNode, "id");
            java::String categoryName = id;
            text(categoryNode, "name", categoryName);
            /// OWN: handed to `WidgetCatalog::addCategory`.
            WidgetCatalogCategory* category = new WidgetCatalogCategory(id, categoryName);
            java::ArrayList<java::String> names;
            addTextArray(categoryNode.path("commands"), names);
            for ( long k = 0; k < names.size(); k++ ) {
                /// BORROW: command of `contextRef`; valid in this function; never deleted here.
                WidgetCommand* commandRef = contextRef->getCommandByName(names.get(k));
                if ( commandRef != nullptr ) {
                    category->addItem(commandRef);
                }
            }
            catalog->addCategory(category);
        }
    }
}

/// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
/// them; never deleted here.
void importModePanels(const JsonNode& panelNodes, Widget* contextRef)
{
    if ( !panelNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < panelNodes.size(); i++ ) {
        const JsonNode& panelNode = panelNodes.path(i);
        java::String name = requiredText(panelNode, "name");
        /// OWN: handed to list `modePanelList`, whose widget deletes it if a mode fails.
        WidgetModePanel* panel = new WidgetModePanel(contextRef);
        panel->setName(name);
        contextRef->addModePanel(panel);

        const JsonNode& modes = panelNode.path("modes");
        if ( !modes.isArray() ) {
            continue;
        }
        for ( long j = 0; j < modes.size(); j++ ) {
            const JsonNode& modeNode = modes.path(j);
            java::ArrayList<java::String> groups;
            java::String catalogName;
            addTextArray(modeNode.path("buttonGroups"), groups);
            text(modeNode, "catalog", catalogName);
            java::String commandName = requiredText(modeNode, "command");
            panel->addModeByName(commandName, groups, catalogName);
        }
    }
}

/// BORROW: `contextRef`: valid during the call; never deleted here.
void importMessages(const JsonNode& messagesNode, Widget* contextRef)
{
    if ( !messagesNode.isObject() ) {
        return;
    }

    // C++ port note: Jackson's `fields()` are its `fieldNames()` and their
    // values
    java::Iterator<java::String> fields = messagesNode.fieldNames();
    while ( fields.hasNext() ) {
        const java::String& field = fields.next();
        contextRef->addMessage(field, messagesNode.path(field).asText());
    }
}

}

Widget* GuiPersistence::importAquynzaGui(java::InputStream* sourceRef,
                                         const java::String& globalDataPath)
{
    ObjectMapper json;
    JsonNode root = json.readTree(sourceRef);
    if ( !json.getReadProblem().isEmpty() ) {
        // C++ port note: the mapper does not throw, so the exception of
        // Jackson for a source that is not JSON is thrown here
        throw jackson::core::JsonProcessingException(json.getReadProblem());
    }
    /// OWN: deleted in this function, handed to `contextRef`, returned to the caller.
    Widget* context = new Widget();

    try {
        importCommands(root.path("commands"), context, globalDataPath);
        importVariables(root.path("variables"), context);
        importMenubar(root.path("menubar"), context);
        importPopups(root.path("popups"), context);
        importButtonGroups(root.path("buttonGroups"), context);
        importDialogs(root.path("dialogs"), context);
        importCatalogs(root.path("catalogs"), context);
        importModePanels(root.path("modePanels"), context);
        importMessages(root.path("messages"), context);
    }
    catch ( ... ) {
        delete context;
        throw;
    }

    return context;
}
