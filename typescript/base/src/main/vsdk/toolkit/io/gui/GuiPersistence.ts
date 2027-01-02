import { String as JavaString } from "../../../../java/lang/String.js";
import { ExceptionWidgetBadName } from "../../gui/widget/ExceptionWidgetBadName.js";
import { Widget } from "../../gui/widget/Widget.js";
import { WidgetButtonGroup } from "../../gui/widget/WidgetButtonGroup.js";
import { WidgetCatalog } from "../../gui/widget/WidgetCatalog.js";
import { WidgetCatalogCategory } from "../../gui/widget/WidgetCatalogCategory.js";
import { WidgetCommand } from "../../gui/widget/WidgetCommand.js";
import { WidgetDialog } from "../../gui/widget/WidgetDialog.js";
import { WidgetMenu } from "../../gui/widget/WidgetMenu.js";
import type { WidgetMenuElement } from "../../gui/widget/WidgetMenuElement.js";
import { WidgetMenuItem } from "../../gui/widget/WidgetMenuItem.js";
import { WidgetModePanel } from "../../gui/widget/WidgetModePanel.js";
import { WidgetBooleanVariable } from "../../gui/widget/variable/WidgetBooleanVariable.js";
import { WidgetColorRgbVariable } from "../../gui/widget/variable/WidgetColorRgbVariable.js";
import { WidgetDoubleVariable } from "../../gui/widget/variable/WidgetDoubleVariable.js";
import { WidgetIntegerVariable } from "../../gui/widget/variable/WidgetIntegerVariable.js";
import { WidgetStringVariable } from "../../gui/widget/variable/WidgetStringVariable.js";
import type { WidgetVariable } from "../../gui/widget/variable/WidgetVariable.js";
import { WidgetVector3DVariable } from "../../gui/widget/variable/WidgetVector3DVariable.js";
import type { RGBAImageUncompressed } from "../../media/image/RGBAImageUncompressed.js";
import type { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
Reads the images the commands of a GUI definition name (their icons and
transparency masks). Java opens them as `java.io.File`s through
`ImagePersistence`; every runtime supplies its own reader here (i.e. over
`fetch` in a browser), so this class stays platform neutral.
*/
export interface GuiPersistenceImageReader {
    /**
    @param path path of the image, as Java builds it: the global data path, a
    slash and the file name of the GUI definition
    @return the image, with an alpha channel
    */
    importRGBA(path: string): Promise<RGBAImageUncompressed>;

    /**
    @param path path of the image, built as for `importRGBA`
    @return the image, without alpha channel
    */
    importRGB(path: string): Promise<RGBImageUncompressed>;
}

type JsonNode = unknown;

function isObject(node: JsonNode): node is Record<string, JsonNode> {
    return typeof node === "object" && node !== null && !Array.isArray(node);
}

/**
Jackson's `JsonNode.path(fieldName)`: the field of an object, or a missing
node (here `undefined`) for anything else.
*/
function path(node: JsonNode, fieldName: string): JsonNode {
    return isObject(node) ? node[fieldName] : undefined;
}

/**
Jackson's `JsonNode.asText()`: the text of a scalar, "null" for a JSON null and
an empty string for objects and arrays. Jackson writes a floating point number
read as such with a decimal part ("1.0"); `JSON.parse` keeps no such
distinction, so a number prints as in JavaScript.
*/
function asText(node: JsonNode): string {
    if (node === null) {
        return "null";
    }
    if (typeof node === "string") {
        return node;
    }
    if (typeof node === "number" || typeof node === "boolean") {
        return String(node);
    }
    return "";
}

/**
Java's `String.equalsIgnoreCase`, on the strings of JavaScript
*/
function equalsIgnoreCase(a: string, b: string): boolean {
    return new JavaString(a).equalsIgnoreCase(b);
}

export class GuiPersistence extends FilePersistenceElement {
    /**
    Imports the Vitral widget GUI model from the modern JSON representation.

    The public method name is preserved because older applications already call
    this entry point; only the on-disk format changed from Aquynza .gui text to
    JSON.

    Java reads the definition from an `InputStream` and its images from files;
    here the definition arrives as its JSON text, and the images through the
    reader of the runtime. Since that reader is asynchronous, so is this method.

    @param source text of the JSON GUI definition
    @param globalDataPath path the image file names of the definition are
    relative to
    @param imageReaderRef reads the images of the commands
    @return the GUI definition
    */
    /// BORROW: `imageReaderRef`: valid during the call
    /// OWN (return): new object; the caller owns it, and with it all its parts
    public static async importAquynzaGui(
        source: string,
        globalDataPath: string,
        imageReaderRef: GuiPersistenceImageReader,
    ): Promise<Widget> {
        // Jackson reads an empty (or blank) source as a missing node
        const root: JsonNode = source.trim() === "" ? undefined : (JSON.parse(source) as JsonNode);
        /// OWN: returned to the caller
        const context = new Widget();

        await GuiPersistence.importCommands(path(root, "commands"), context, globalDataPath, imageReaderRef);
        GuiPersistence.importVariables(path(root, "variables"), context);
        GuiPersistence.importMenubar(path(root, "menubar"), context);
        GuiPersistence.importPopups(path(root, "popups"), context);
        GuiPersistence.importButtonGroups(path(root, "buttonGroups"), context);
        GuiPersistence.importCatalogs(path(root, "catalogs"), context);
        GuiPersistence.importModePanels(path(root, "modePanels"), context);
        GuiPersistence.importDialogs(path(root, "dialogs"), context);
        GuiPersistence.importMessages(path(root, "messages"), context);

        return context;
    }

    /// BORROW: `contextRef`, `imageReaderRef`: valid during the call
    private static async importCommands(
        commandNodes: JsonNode,
        contextRef: Widget,
        globalDataPath: string,
        imageReaderRef: GuiPersistenceImageReader,
    ): Promise<void> {
        if (!Array.isArray(commandNodes)) {
            return;
        }

        for (const commandNode of commandNodes as JsonNode[]) {
            /// OWN: handed to `Widget.addCommand`
            const command = new WidgetCommand();
            command.setId(GuiPersistence.requiredText(commandNode, "id"));
            command.setName(GuiPersistence.text(commandNode, "name"));
            command.setBrief(GuiPersistence.text(commandNode, "brief"));
            command.setIconOutline(GuiPersistence.text(commandNode, "iconOutline"));
            command.setShortcut(GuiPersistence.text(commandNode, "shortcut"));
            command.setDisabledReason(GuiPersistence.text(commandNode, "disabledReason"));

            /// BORROW: element of `commandNode`; valid in this function
            const helpRef: JsonNode = isObject(commandNode) ? commandNode["help"] : undefined;
            // Jackson's get gives a NullNode (whose text is "null") for a JSON null
            if (helpRef !== undefined) {
                if (Array.isArray(helpRef)) {
                    for (const line of helpRef as JsonNode[]) {
                        command.appendToHelp(asText(line));
                    }
                } else {
                    command.setHelp(asText(helpRef));
                }
            }

            await GuiPersistence.loadCommandImage(
                command,
                commandNode,
                "icon",
                globalDataPath,
                true,
                false,
                imageReaderRef,
            );
            await GuiPersistence.loadCommandImage(
                command,
                commandNode,
                "secondaryIcon",
                globalDataPath,
                false,
                false,
                imageReaderRef,
            );
            await GuiPersistence.loadCommandImage(
                command,
                commandNode,
                "iconTransparency",
                globalDataPath,
                true,
                true,
                imageReaderRef,
            );
            await GuiPersistence.loadCommandImage(
                command,
                commandNode,
                "secondaryIconTransparency",
                globalDataPath,
                false,
                true,
                imageReaderRef,
            );
            command.applyTransparency();
            command.applySecondTransparency();

            contextRef.addCommand(command);
        }
    }

    /// BORROW: `commandRef`, `imageReaderRef`: valid during the call
    private static async loadCommandImage(
        commandRef: WidgetCommand,
        commandNode: JsonNode,
        fieldName: string,
        globalDataPath: string,
        primary: boolean,
        transparency: boolean,
        imageReaderRef: GuiPersistenceImageReader,
    ): Promise<void> {
        const filename: string | null = GuiPersistence.text(commandNode, fieldName);
        if (filename === null) {
            return;
        }

        try {
            const file: string = globalDataPath + "/" + filename;
            if (transparency) {
                /// OWN: handed to `WidgetCommand.setIconTransparency`, handed to
                /// `WidgetCommand.setSecondaryIconTransparency`
                const mask: RGBImageUncompressed = await imageReaderRef.importRGB(file);
                if (primary) {
                    commandRef.setIconTransparency(mask);
                } else {
                    commandRef.setSecondaryIconTransparency(mask);
                }
            } else {
                /// OWN: handed to `WidgetCommand.setIcon`, handed to `WidgetCommand.setSecondaryIcon`
                const image: RGBAImageUncompressed = await imageReaderRef.importRGBA(file);
                if (primary) {
                    commandRef.setIcon(image);
                } else {
                    commandRef.setSecondaryIcon(image);
                }
            }
        } catch (e) {
            console.error('Warning: could not read the image file "' + filename + '".');
            console.error(String(e));
        }
    }

    /// BORROW: `contextRef`: valid during the call
    private static importVariables(variableNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(variableNodes)) {
            return;
        }

        for (const variableNode of variableNodes as JsonNode[]) {
            /// OWN: handed to `Widget.addVariable`
            const variable: WidgetVariable | null = GuiPersistence.buildVariable(variableNode);
            if (variable !== null) {
                contextRef.addVariable(variable);
            }
        }
    }

    /// OWN (return): new object, or null for an unknown type; the caller gives it to the context, which owns it
    private static buildVariable(variableNode: JsonNode): WidgetVariable | null {
        const id: string = GuiPersistence.requiredText(variableNode, "id");
        const type: string | null = GuiPersistence.text(variableNode, "type");
        const range: string | null = GuiPersistence.text(variableNode, "range");
        const initialValue: string | null = GuiPersistence.text(variableNode, "initialValue");
        /// OWN: returned to the caller
        let variable: WidgetVariable | null = null;
        if (type !== null && equalsIgnoreCase(type, "double")) {
            variable = new WidgetDoubleVariable();
        } else if (type !== null && (equalsIgnoreCase(type, "Vector3D") || equalsIgnoreCase(type, "Vector3Dd"))) {
            variable = new WidgetVector3DVariable();
        } else if (type !== null && equalsIgnoreCase(type, "ColorRgb")) {
            variable = new WidgetColorRgbVariable();
        } else if (type !== null && equalsIgnoreCase(type, "Integer")) {
            variable = new WidgetIntegerVariable();
        } else if (type !== null && equalsIgnoreCase(type, "boolean")) {
            variable = new WidgetBooleanVariable();
        } else if (type !== null && equalsIgnoreCase(type, "String")) {
            variable = new WidgetStringVariable();
        }

        if (variable === null) {
            return null;
        }

        variable.setName(id);
        if (range !== null) {
            variable.setValidRange(range);
        }
        if (initialValue !== null) {
            variable.setInitialvalue(initialValue);
        }
        return variable;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    private static importMenubar(menubarNode: JsonNode, contextRef: Widget): void {
        if (menubarNode === undefined || menubarNode === null) {
            return;
        }
        contextRef.setMenubar(GuiPersistence.buildMenu(menubarNode, contextRef, true));
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    private static importPopups(popupNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(popupNodes)) {
            return;
        }

        for (const popupNode of popupNodes as JsonNode[]) {
            contextRef.addPopupMenu(GuiPersistence.buildMenu(popupNode, contextRef, true));
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    /// OWN (return): new menu; the caller gives it to the context or to a parent menu; released by the `Widget` context
    private static buildMenu(menuNode: JsonNode, contextRef: Widget, registerChildPopups: boolean): WidgetMenu {
        /// OWN: returned to the caller
        const menu = new WidgetMenu(contextRef);
        menu.setName(GuiPersistence.requiredText(menuNode, "name"));

        const children: JsonNode = path(menuNode, "children");
        if (Array.isArray(children)) {
            for (const child of children as JsonNode[]) {
                const type: string | null = GuiPersistence.text(child, "type");
                if (type === "menu") {
                    /// OWN: handed to its parent menu, and maybe to the popups; the `Widget` context owns it once
                    const childMenu: WidgetMenu = GuiPersistence.buildMenu(child, contextRef, registerChildPopups);
                    if (registerChildPopups) {
                        contextRef.addPopupMenu(childMenu);
                    }
                    menu.addChild(childMenu);
                } else if (type === "item") {
                    menu.addChild(GuiPersistence.buildMenuItem(child, contextRef));
                }
            }
        }

        return menu;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    /// OWN (return): new object; the caller gives it to a menu; released by the `Widget` context
    private static buildMenuItem(itemNode: JsonNode, contextRef: Widget): WidgetMenuElement {
        /// OWN: returned to the caller
        const item = new WidgetMenuItem(contextRef);
        const name: string | null = GuiPersistence.text(itemNode, "name");
        if (name !== null) {
            item.setName(name);
        }

        const modifiers: JsonNode = path(itemNode, "modifiers");
        if (Array.isArray(modifiers)) {
            for (const modifier of modifiers as JsonNode[]) {
                item.addModifier(asText(modifier));
            }
        }

        return item;
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    private static importButtonGroups(buttonGroupNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(buttonGroupNodes)) {
            return;
        }

        for (const buttonGroupNode of buttonGroupNodes as JsonNode[]) {
            /// OWN: handed to `Widget.addButtonGroup`
            const group = new WidgetButtonGroup(contextRef);
            group.setName(GuiPersistence.requiredText(buttonGroupNode, "name"));
            group.setShowIcons(GuiPersistence.booleanValue(buttonGroupNode, "showIcons", false));
            group.setShowText(GuiPersistence.booleanValue(buttonGroupNode, "showText", false));
            group.setTitle(GuiPersistence.booleanValue(buttonGroupNode, "showTitle", false));

            const direction: string | null = GuiPersistence.text(buttonGroupNode, "direction");
            if (direction === "horizontal") {
                group.setDirection(WidgetButtonGroup.HORIZONTAL);
            } else {
                group.setDirection(WidgetButtonGroup.VERTICAL);
            }

            const commands: JsonNode = path(buttonGroupNode, "commands");
            if (Array.isArray(commands)) {
                for (const command of commands as JsonNode[]) {
                    group.addCommandByName(asText(command));
                }
            }

            contextRef.addButtonGroup(group);
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    private static importCatalogs(catalogNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(catalogNodes)) {
            return;
        }

        for (const catalogNode of catalogNodes as JsonNode[]) {
            /// OWN: handed to `Widget.addCatalog`
            const catalog = new WidgetCatalog(contextRef);
            catalog.setName(GuiPersistence.requiredText(catalogNode, "name"));
            const pageSize: string | null = GuiPersistence.text(catalogNode, "pageSize");
            if (pageSize !== null && Number.isFinite(Number(pageSize))) {
                catalog.setPageSize(Number(pageSize));
            }

            const categories: JsonNode = path(catalogNode, "categories");
            if (Array.isArray(categories)) {
                for (const categoryNode of categories as JsonNode[]) {
                    const id: string = GuiPersistence.requiredText(categoryNode, "id");
                    /// OWN: handed to `WidgetCatalog.addCategory`
                    const category = new WidgetCatalogCategory(id, GuiPersistence.text(categoryNode, "name") ?? id);
                    const names: string[] = [];
                    GuiPersistence.addTextArray(path(categoryNode, "commands"), names);
                    for (const commandName of names) {
                        /// BORROW: command of `contextRef`; valid in this function
                        const commandRef: WidgetCommand | null = contextRef.getCommandByName(commandName);
                        if (commandRef !== null) {
                            category.addItem(commandRef);
                        }
                    }
                    catalog.addCategory(category);
                }
            }

            contextRef.addCatalog(catalog);
        }
    }

    /// BORROW: `contextRef`: context being built, kept in the new parts; it owns them and outlives them
    private static importModePanels(panelNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(panelNodes)) {
            return;
        }

        for (const panelNode of panelNodes as JsonNode[]) {
            /// OWN: handed to `Widget.addModePanel`
            const panel = new WidgetModePanel(contextRef);
            panel.setName(GuiPersistence.requiredText(panelNode, "name"));

            const modes: JsonNode = path(panelNode, "modes");
            if (Array.isArray(modes)) {
                for (const modeNode of modes as JsonNode[]) {
                    const groups: string[] = [];
                    GuiPersistence.addTextArray(path(modeNode, "buttonGroups"), groups);
                    panel.addModeByName(
                        GuiPersistence.requiredText(modeNode, "command"),
                        groups,
                        GuiPersistence.text(modeNode, "catalog"),
                    );
                }
            }

            contextRef.addModePanel(panel);
        }
    }

    /// BORROW: `contextRef`: valid during the call
    private static importDialogs(dialogNodes: JsonNode, contextRef: Widget): void {
        if (!Array.isArray(dialogNodes)) {
            return;
        }

        for (const dialogNode of dialogNodes as JsonNode[]) {
            contextRef.addDialog(GuiPersistence.buildDialog(dialogNode, contextRef));
        }
    }

    /// BORROW: `contextRef`: valid during the call
    /// OWN (return): new dialog; the caller gives it to the context or to a parent dialog; released by the `Widget`
    /// context
    private static buildDialog(dialogNode: JsonNode, contextRef: Widget): WidgetDialog {
        /// OWN: returned to the caller
        const dialog = new WidgetDialog();
        dialog.setId(GuiPersistence.requiredText(dialogNode, "id"));
        dialog.setName(GuiPersistence.text(dialogNode, "name"));
        dialog.setCollapsable(GuiPersistence.booleanValue(dialogNode, "collapsable", false));

        const orientation: string | null = GuiPersistence.text(dialogNode, "orientation");
        if (orientation === "horizontal") {
            dialog.setOrientation(WidgetDialog.ORIENTATION_HORIZONTAL);
        } else if (orientation === "vertical") {
            dialog.setOrientation(WidgetDialog.ORIENTATION_VERTICAL);
        }

        GuiPersistence.addTextArray(path(dialogNode, "variables"), dialog.getPendingVariableNames());
        GuiPersistence.addTextArray(path(dialogNode, "commands"), dialog.getPendingCommandNames());
        GuiPersistence.addTextArray(path(dialogNode, "dialogRefs"), dialog.getPendingDialogRefNames());

        const children: JsonNode = path(dialogNode, "dialogs");
        if (Array.isArray(children)) {
            for (const child of children as JsonNode[]) {
                dialog.getChildren().push(GuiPersistence.buildDialog(child, contextRef));
            }
        }

        return dialog;
    }

    private static addTextArray(source: JsonNode, destination: string[]): void {
        if (!Array.isArray(source)) {
            return;
        }
        for (const value of source as JsonNode[]) {
            destination.push(asText(value));
        }
    }

    /// BORROW: `contextRef`: valid during the call
    private static importMessages(messagesNode: JsonNode, contextRef: Widget): void {
        if (!isObject(messagesNode)) {
            return;
        }

        for (const [key, value] of Object.entries(messagesNode)) {
            contextRef.addMessage(key, asText(value));
        }
    }

    private static text(node: JsonNode, fieldName: string): string | null {
        const value: JsonNode = isObject(node) ? node[fieldName] : undefined;
        if (value === undefined || value === null) {
            return null;
        }
        return asText(value);
    }

    private static requiredText(node: JsonNode, fieldName: string): string {
        const value: string | null = GuiPersistence.text(node, fieldName);
        if (value === null || value.length === 0) {
            throw new ExceptionWidgetBadName();
        }
        return value;
    }

    private static booleanValue(node: JsonNode, fieldName: string, defaultValue: boolean): boolean {
        /// BORROW: element of `node`; valid in this function
        const valueRef: JsonNode = isObject(node) ? node[fieldName] : undefined;
        if (valueRef === undefined || valueRef === null) {
            return defaultValue;
        }
        if (typeof valueRef === "boolean") {
            return valueRef;
        }
        const text: string = asText(valueRef).toLowerCase();
        return text === "true" || text === "on";
    }
}
