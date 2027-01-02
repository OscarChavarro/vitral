package vsdk.toolkit.io.gui;

// Java basic classes
import java.io.File;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.Map;

// External libraries
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

// Vitral classes
import vsdk.toolkit.gui.widget.ExceptionWidgetBadName;
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetButtonGroup;
import vsdk.toolkit.gui.widget.WidgetCatalog;
import vsdk.toolkit.gui.widget.WidgetCatalogCategory;
import vsdk.toolkit.gui.widget.WidgetCommand;
import vsdk.toolkit.gui.widget.WidgetDialog;
import vsdk.toolkit.gui.widget.WidgetMenu;
import vsdk.toolkit.gui.widget.WidgetMenuElement;
import vsdk.toolkit.gui.widget.WidgetMenuItem;
import vsdk.toolkit.gui.widget.WidgetModePanel;
import vsdk.toolkit.gui.widget.variable.WidgetBooleanVariable;
import vsdk.toolkit.gui.widget.variable.WidgetColorRgbVariable;
import vsdk.toolkit.gui.widget.variable.WidgetDoubleVariable;
import vsdk.toolkit.gui.widget.variable.WidgetIntegerVariable;
import vsdk.toolkit.gui.widget.variable.WidgetStringVariable;
import vsdk.toolkit.gui.widget.variable.WidgetVariable;
import vsdk.toolkit.gui.widget.variable.WidgetVector3DVariable;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

public class GuiPersistence extends FilePersistenceElement {
    private static final ObjectMapper JSON = new ObjectMapper();

    /**
    Imports the Vitral widget GUI model from the modern JSON representation.

    The public method name is preserved because older applications already call
    this entry point; only the on-disk format changed from Aquynza .gui text to
    JSON.
    */
    /// BORROW: `sourceRef`: valid during the call.
    /// OWN (return): new object; the caller holds it, and with it all its parts.
    public static Widget importAquynzaGui(
        InputStream sourceRef,
        String globalDataPath) throws Exception {
        JsonNode root = JSON.readTree(sourceRef);
        /// OWN: used only in this method, handed to `context`, returned to the caller.
        Widget context = new Widget();

        importCommands(root.path("commands"), context, globalDataPath);
        importVariables(root.path("variables"), context);
        importMenubar(root.path("menubar"), context);
        importPopups(root.path("popups"), context);
        importButtonGroups(root.path("buttonGroups"), context);
        importDialogs(root.path("dialogs"), context);
        importCatalogs(root.path("catalogs"), context);
        importModePanels(root.path("modePanels"), context);
        importMessages(root.path("messages"), context);

        return context;
    }

    /// BORROW: `contextRef`: valid during the call.
    private static void importCommands(
        JsonNode commandNodes,
        Widget contextRef,
        String globalDataPath) throws Exception {
        if (!commandNodes.isArray()) {
            return;
        }

        for (JsonNode commandNode : commandNodes) {
            /// OWN: handed to list `commandList`.
            WidgetCommand command = new WidgetCommand();
            command.setId(requiredText(commandNode, "id"));
            command.setName(text(commandNode, "name"));
            command.setBrief(text(commandNode, "brief"));
            command.setIconOutline(text(commandNode, "iconOutline"));
            command.setShortcut(text(commandNode, "shortcut"));
            command.setDisabledReason(text(commandNode, "disabledReason"));

            /// BORROW: element of `commandNode`; valid in this method.
            JsonNode helpRef = commandNode.get("help");
            if (helpRef != null) {
                if (helpRef.isArray()) {
                    for (JsonNode line : helpRef) {
                        command.appendToHelp(line.asText());
                    }
                }
                else {
                    command.setHelp(helpRef.asText());
                }
            }

            loadCommandImage(command, commandNode, "icon", globalDataPath, true, false);
            loadCommandImage(command, commandNode, "secondaryIcon", globalDataPath, false, false);
            loadCommandImage(command, commandNode, "iconTransparency", globalDataPath, true, true);
            loadCommandImage(command, commandNode, "secondaryIconTransparency", globalDataPath, false, true);
            command.applyTransparency();
            command.applySecondTransparency();

            contextRef.addCommand(command);
        }
    }

    /// BORROW: `commandRef`: valid during the call.
    private static void loadCommandImage(
        WidgetCommand commandRef,
        JsonNode commandNode,
        String fieldName,
        String globalDataPath,
        boolean primary,
        boolean transparency) {
        String filename = text(commandNode, fieldName);
        if (filename == null) {
            return;
        }

        try {
            File file = new File(globalDataPath + "/" + filename);
            if (transparency) {
                /// OWN: used only in this method, handed to `iconTransparency`, handed to
                /// `secondaryIconTransparency`.
                RGBImageUncompressed mask = ImagePersistence.importRGB(file);
                if (primary) {
                    commandRef.setIconTransparency(mask);
                }
                else {
                    commandRef.setSecondaryIconTransparency(mask);
                }
            }
            else {
                /// OWN: used only in this method, handed to `icon`, handed to `secondaryIcon`.
                RGBAImageUncompressed image = ImagePersistence.importRGBA(file);
                if (primary) {
                    commandRef.setIcon(image);
                }
                else {
                    commandRef.setSecondaryIcon(image);
                }
            }
        }
        catch (Exception e) {
            System.err.println("Warning: could not read the image file \"" + filename + "\".");
            System.err.println(e);
        }
    }

    /// BORROW: `contextRef`: valid during the call.
    private static void importVariables(JsonNode variableNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!variableNodes.isArray()) {
            return;
        }

        for (JsonNode variableNode : variableNodes) {
            /// OWN: handed to list `variableList`.
            WidgetVariable variable = buildVariable(variableNode);
            if (variable != null) {
                contextRef.addVariable(variable);
            }
        }
    }

    /// OWN (return): new object, or null for an unknown type; the caller gives it to the context,
    /// which holds it.
    private static WidgetVariable buildVariable(JsonNode variableNode)
        throws ExceptionWidgetBadName {
        String id = requiredText(variableNode, "id");
        String type = text(variableNode, "type");
        String range = text(variableNode, "range");
        String initialValue = text(variableNode, "initialValue");

        /// OWN: used only in this method, returned to the caller.
        WidgetVariable variable = null;
        if (type != null && type.equalsIgnoreCase("double")) {
            variable = new WidgetDoubleVariable();
        }
        else if (type != null &&
                 (type.equalsIgnoreCase("Vector3D") ||
                  type.equalsIgnoreCase("Vector3Dd"))) {
            variable = new WidgetVector3DVariable();
        }
        else if (type != null && type.equalsIgnoreCase("ColorRgb")) {
            variable = new WidgetColorRgbVariable();
        }
        else if (type != null && type.equalsIgnoreCase("Integer")) {
            variable = new WidgetIntegerVariable();
        }
        else if (type != null && type.equalsIgnoreCase("boolean")) {
            variable = new WidgetBooleanVariable();
        }
        else if (type != null && type.equalsIgnoreCase("String")) {
            variable = new WidgetStringVariable();
        }

        if (variable == null) {
            return null;
        }

        variable.setName(id);
        if (range != null) {
            variable.setValidRange(range);
        }
        if (initialValue != null) {
            variable.setInitialvalue(initialValue);
        }
        return variable;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    private static void importMenubar(JsonNode menubarNode, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (menubarNode == null || menubarNode.isMissingNode() || menubarNode.isNull()) {
            return;
        }
        contextRef.setMenubar(buildMenu(menubarNode, contextRef, true));
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    private static void importPopups(JsonNode popupNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!popupNodes.isArray()) {
            return;
        }

        for (JsonNode popupNode : popupNodes) {
            contextRef.addPopupMenu(buildMenu(popupNode, contextRef, true));
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    /// OWN (return): new menu; the caller gives it to the context or to a parent menu; released by
    /// the `Widget` context.
    private static WidgetMenu buildMenu(
        JsonNode menuNode,
        Widget contextRef,
        boolean registerChildPopups) throws ExceptionWidgetBadName {
        /// OWN: handed to list `popupMenuList`, returned to the caller.
        WidgetMenu menu = new WidgetMenu(contextRef);
        menu.setName(requiredText(menuNode, "name"));

        JsonNode children = menuNode.path("children");
        if (children.isArray()) {
            for (JsonNode child : children) {
                String type = text(child, "type");
                if ("menu".equals(type)) {
                    /// OWN: handed to its parent menu, and maybe to the popups; the `Widget`
                    /// context releases it once.
                    WidgetMenu childMenu = buildMenu(child, contextRef, registerChildPopups);
                    if (registerChildPopups) {
                        contextRef.addPopupMenu(childMenu);
                    }
                    menu.addChild(childMenu);
                }
                else if ("item".equals(type)) {
                    menu.addChild(buildMenuItem(child, contextRef));
                }
            }
        }

        return menu;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    /// OWN (return): new object; the caller gives it to a menu; released by the `Widget` context.
    private static WidgetMenuElement buildMenuItem(JsonNode itemNode, Widget contextRef) {
        /// OWN: returned to the caller.
        WidgetMenuItem item = new WidgetMenuItem(contextRef);
        String name = text(itemNode, "name");
        if (name != null) {
            item.setName(name);
        }

        JsonNode modifiers = itemNode.path("modifiers");
        if (modifiers.isArray()) {
            for (JsonNode modifier : modifiers) {
                item.addModifier(modifier.asText());
            }
        }

        return item;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    private static void importButtonGroups(JsonNode buttonGroupNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!buttonGroupNodes.isArray()) {
            return;
        }

        for (JsonNode buttonGroupNode : buttonGroupNodes) {
            /// OWN: handed to list `buttonGroupList`.
            WidgetButtonGroup group = new WidgetButtonGroup(contextRef);
            group.setName(requiredText(buttonGroupNode, "name"));
            group.setShowIcons(booleanValue(buttonGroupNode, "showIcons", false));
            group.setShowText(booleanValue(buttonGroupNode, "showText", false));
            group.setTitle(booleanValue(buttonGroupNode, "showTitle", false));

            String direction = text(buttonGroupNode, "direction");
            if ("horizontal".equals(direction)) {
                group.setDirection(WidgetButtonGroup.HORIZONTAL);
            }
            else {
                group.setDirection(WidgetButtonGroup.VERTICAL);
            }

            JsonNode commands = buttonGroupNode.path("commands");
            if (commands.isArray()) {
                for (JsonNode command : commands) {
                    group.addCommandByName(command.asText());
                }
            }

            contextRef.addButtonGroup(group);
        }
    }

    /// BORROW: `contextRef`: valid during the call.
    private static void importDialogs(JsonNode dialogNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!dialogNodes.isArray()) {
            return;
        }

        for (JsonNode dialogNode : dialogNodes) {
            contextRef.addDialog(buildDialog(dialogNode, contextRef));
        }
    }

    /// BORROW: `contextRef`: valid during the call.
    /// OWN (return): new dialog; the caller gives it to the context or to a parent dialog; released
    /// by the `Widget` context.
    private static WidgetDialog buildDialog(JsonNode dialogNode, Widget contextRef)
        throws ExceptionWidgetBadName {
        /// OWN: handed to list `dialogList`, returned to the caller.
        WidgetDialog dialog = new WidgetDialog();
        dialog.setId(requiredText(dialogNode, "id"));
        dialog.setName(text(dialogNode, "name"));
        dialog.setCollapsable(booleanValue(dialogNode, "collapsable", false));

        String orientation = text(dialogNode, "orientation");
        if ("horizontal".equals(orientation)) {
            dialog.setOrientation(WidgetDialog.ORIENTATION_HORIZONTAL);
        }
        else if ("vertical".equals(orientation)) {
            dialog.setOrientation(WidgetDialog.ORIENTATION_VERTICAL);
        }

        addTextArray(dialogNode.path("variables"), dialog.getPendingVariableNames());
        addTextArray(dialogNode.path("commands"), dialog.getPendingCommandNames());
        addTextArray(dialogNode.path("dialogRefs"), dialog.getPendingDialogRefNames());

        JsonNode children = dialogNode.path("dialogs");
        if (children.isArray()) {
            for (JsonNode child : children) {
                dialog.getChildren().add(buildDialog(child, contextRef));
            }
        }

        return dialog;
    }

    private static void addTextArray(JsonNode source, ArrayList<String> destination) {
        if (!source.isArray()) {
            return;
        }
        for (JsonNode value : source) {
            destination.add(value.asText());
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    private static void importCatalogs(JsonNode catalogNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!catalogNodes.isArray()) {
            return;
        }

        for (JsonNode catalogNode : catalogNodes) {
            /// OWN: handed to list `catalogList`.
            WidgetCatalog catalog = new WidgetCatalog(contextRef);
            catalog.setName(requiredText(catalogNode, "name"));
            double pageSize = catalogNode.path("pageSize").asDouble(Double.NaN);
            if (Double.isFinite(pageSize)) {
                catalog.setPageSize((int)pageSize);
            }

            JsonNode categories = catalogNode.path("categories");
            if (categories.isArray()) {
                for (JsonNode categoryNode : categories) {
                    String id = requiredText(categoryNode, "id");
                    String name = text(categoryNode, "name");
                    /// OWN: handed to `WidgetCatalog.addCategory`.
                    WidgetCatalogCategory category = new WidgetCatalogCategory(id, name == null ? id : name);
                    ArrayList<String> names = new ArrayList<String>();
                    addTextArray(categoryNode.path("commands"), names);
                    for (String commandName : names) {
                        /// BORROW: command of `contextRef`; valid in this method.
                        WidgetCommand commandRef = contextRef.getCommandByName(commandName);
                        if (commandRef != null) {
                            category.addItem(commandRef);
                        }
                    }
                    catalog.addCategory(category);
                }
            }

            contextRef.addCatalog(catalog);
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives
    /// them.
    private static void importModePanels(JsonNode panelNodes, Widget contextRef)
        throws ExceptionWidgetBadName {
        if (!panelNodes.isArray()) {
            return;
        }

        for (JsonNode panelNode : panelNodes) {
            /// OWN: handed to list `modePanelList`.
            WidgetModePanel panel = new WidgetModePanel(contextRef);
            panel.setName(requiredText(panelNode, "name"));

            JsonNode modes = panelNode.path("modes");
            if (modes.isArray()) {
                for (JsonNode modeNode : modes) {
                    ArrayList<String> groups = new ArrayList<String>();
                    addTextArray(modeNode.path("buttonGroups"), groups);
                    panel.addModeByName(requiredText(modeNode, "command"), groups, text(modeNode, "catalog"));
                }
            }

            contextRef.addModePanel(panel);
        }
    }

    /// BORROW: `contextRef`: valid during the call.
    private static void importMessages(JsonNode messagesNode, Widget contextRef) {
        if (!messagesNode.isObject()) {
            return;
        }

        Iterator<Map.Entry<String, JsonNode>> fields = messagesNode.fields();
        while (fields.hasNext()) {
            Map.Entry<String, JsonNode> field = fields.next();
            contextRef.addMessage(field.getKey(), field.getValue().asText());
        }
    }

    private static String text(JsonNode node, String fieldName) {
        JsonNode value = node.get(fieldName);
        if (value == null || value.isNull()) {
            return null;
        }
        return value.asText();
    }

    private static String requiredText(JsonNode node, String fieldName)
        throws ExceptionWidgetBadName {
        String value = text(node, fieldName);
        if (value == null || value.length() == 0) {
            throw new ExceptionWidgetBadName();
        }
        return value;
    }

    private static boolean booleanValue(JsonNode node, String fieldName, boolean defaultValue) {
        /// BORROW: element of `node`; valid in this method.
        JsonNode valueRef = node.get(fieldName);
        if (valueRef == null || valueRef.isNull()) {
            return defaultValue;
        }
        if (valueRef.isBoolean()) {
            return valueRef.asBoolean();
        }
        String text = valueRef.asText();
        return "true".equalsIgnoreCase(text) || "on".equalsIgnoreCase(text);
    }
}
