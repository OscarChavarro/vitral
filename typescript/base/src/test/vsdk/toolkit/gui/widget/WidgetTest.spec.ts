import { describe, expect, it } from "vitest";
import { ExceptionWidgetBadName } from "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.js";
import { ExceptionWidgetParseError } from "vsdk/toolkit/gui/widget/ExceptionWidgetParseError.js";
import { Widget } from "vsdk/toolkit/gui/widget/Widget.js";
import { WidgetButtonGroup } from "vsdk/toolkit/gui/widget/WidgetButtonGroup.js";
import { WidgetCommand } from "vsdk/toolkit/gui/widget/WidgetCommand.js";
import { WidgetCommandExecutor } from "vsdk/toolkit/gui/widget/WidgetCommandExecutor.js";
import { WidgetDialog } from "vsdk/toolkit/gui/widget/WidgetDialog.js";
import { WidgetMenu } from "vsdk/toolkit/gui/widget/WidgetMenu.js";
import { WidgetDoubleVariable } from "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetTest.java`.
A widget keeps the commands, variables, menus, button groups, dialogs and
messages of an interface, found by their names.
*/
describe("WidgetTest", () => {
    function command(id: string): WidgetCommand {
        const result = new WidgetCommand();
        result.setId(id);
        return result;
    }

    it("given_registeredElements_when_lookingThemUp_then_findsThemByName", () => {
        // 1. Arrange
        const widget = new Widget();
        const open = command("IDC_OPEN");
        const save = command("IDC_SAVE");
        widget.addCommand(open);
        widget.addCommand(save);
        const popup = new WidgetMenu(widget);
        popup.setName("&Edit");
        widget.addPopupMenu(popup);
        const group = new WidgetButtonGroup(widget);
        group.setName("files");
        widget.addButtonGroup(group);
        const dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        widget.addDialog(dialog);
        const radius = new WidgetDoubleVariable();
        radius.setName("sphere.radius");
        widget.addVariable(radius);
        widget.addMessage("IDS_HELLO", "Hello");

        // Action / Assert
        expect(widget.getCommandByName("IDC_SAVE")).toBe(save);
        expect(widget.getCommandByName("IDC_CLOSE")).toBeNull();
        expect(widget.getPopup("Edit")).toBe(popup);
        expect(widget.getPopup("View")).toBeNull();
        expect(widget.getButtonGroup("files")).toBe(group);
        expect(widget.getButtonGroup("tools")).toBeNull();
        expect(widget.getButtonGroup(null)).toBeNull();
        expect(widget.getDialogById("IDD_OPTIONS")).toBe(dialog);
        expect(widget.getDialogById("IDD_ABOUT")).toBeNull();
        expect(widget.getDialogList()).toEqual([dialog]);
        expect(widget.getVariableByName("sphere.radius")).toBe(radius);
        expect(widget.getVariableByName("radius")).toBeNull();
        // A message without text is its own identifier
        expect(widget.getMessage("IDS_HELLO")).toBe("Hello");
        expect(widget.getMessage("IDS_BYE")).toBe("IDS_BYE");
    });

    it("given_buttonGroup_when_addingCommandsByName_then_keepsTheKnownOnesInOrder", () => {
        // 1. Arrange
        const widget = new Widget();
        const open = command("IDC_OPEN");
        const save = command("IDC_SAVE");
        widget.addCommand(open);
        widget.addCommand(save);
        const group = new WidgetButtonGroup(widget);

        // Action
        group.addCommandByName("IDC_SAVE");
        group.addCommandByName("IDC_UNKNOWN");
        group.addCommandByName("IDC_OPEN");
        group.setDirection(WidgetButtonGroup.VERTICAL);
        group.setShowText(true);
        group.setShowIcons(false);
        group.setTitle(true);

        // Assert
        expect(group.getCommands()).toEqual([save, open]);
        expect(group.getDirection()).toBe(WidgetButtonGroup.VERTICAL);
        expect(group.isShowTextSet()).toBe(true);
        expect(group.isShowIconsSet()).toBe(false);
        expect(group.isShowTitleSet()).toBe(true);
    });

    it("given_widget_when_printingIt_then_reportsItsCommandsMenubarDialogsAndVariables", () => {
        // 1. Arrange
        const widget = new Widget();
        widget.addCommand(command("IDC_OPEN"));
        const withoutMenubar = widget.toString();
        const menubar = new WidgetMenu(widget);
        menubar.setName("Main");
        widget.setMenubar(menubar);
        const dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        widget.addDialog(dialog);
        const radius = new WidgetDoubleVariable();
        radius.setName("radius");
        widget.addVariable(radius);

        // Action
        const withMenubar = widget.toString();

        // Assert
        expect(widget.getMenubar()).toBe(menubar);
        expect(withoutMenubar).toContain("contains 0 popup submenu structures registered\n");
        expect(withoutMenubar).toContain("contains 1 commands registered\n");
        expect(withoutMenubar).toContain("  - Command [IDC_OPEN]:\n");
        expect(withoutMenubar).toContain("There is NO menubar!");
        expect(withMenubar).toContain('There is a menubar active, called "Main"\n');
        expect(withMenubar).toContain('Menu "Main"\n');
        expect(withMenubar).toContain("    DIALOG: IDD_OPTIONS\n");
        expect(withMenubar).toContain("     NAME: radius\n");
    });

    it("given_commandExecutor_when_cachingIds_then_givesTheirCommands", () => {
        // 1. Arrange
        const executed: string[] = [];
        const executor = new (class extends WidgetCommandExecutor {
            public executeMenuCommand(inIdCommand: string): boolean {
                executed.push(inIdCommand);
                return true;
            }
        })();

        // Action
        executor.addIdToCommandCache(7, "IDC_OPEN");
        executor.addIdToCommandCache(8, "IDC_SAVE");
        executor.addIdToCommandCache(7, "IDC_CLOSE");
        const done = executor.executeMenuCommand(executor.getCommandFromId(8)!);

        // Assert
        expect(executor.getCommandFromId(7)).toBe("IDC_CLOSE");
        expect(executor.getCommandFromId(9)).toBeNull();
        expect(done).toBe(true);
        expect(executed).toEqual(["IDC_SAVE"]);
    });

    it("given_widgetExceptions_when_printingThem_then_describeTheProblem", () => {
        // 1. Arrange / Action / Assert
        expect(new ExceptionWidgetBadName().toString()).toBe("Bad name");
        expect(new ExceptionWidgetParseError().toString()).toBe("Parse error reading GUI data");
    });
});
