import { describe, expect, it } from "vitest";
import { WidgetMenu } from "vsdk/toolkit/gui/widget/WidgetMenu.js";
import { WidgetMenuItem } from "vsdk/toolkit/gui/widget/WidgetMenuItem.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetMenuTest.java`.
The names of the menus and their items are coded as in the resources of the
Windows SDK: an ampersand before the mnemonic, a tab before the accelerator,
and #XXXX for the Unicode character of hexadecimal code XXXX. A Java `char`
is a one character string, and '\0' is "\0".
*/
describe("WidgetMenuTest", () => {
    it("given_codedNames_when_settingThem_then_separatesNameMnemonicAndAccelerator", () => {
        // 1. Arrange
        const codedNames = ["&Open\tCtrl+O", "Save &As", "#00e1rbol", "100##", "End&", "Plain"];
        const names = ["Open", "Save As", "árbol", "100#", "End", "Plain"];
        const mnemonics = ["O", "A", "\0", "\0", "\0", "\0"];
        const accelerators = ["Ctrl+O", null, null, null, null, null];

        for (let i = 0; i < codedNames.length; i++) {
            const item = new WidgetMenuItem(null);
            const menu = new WidgetMenu(null);

            // Action
            item.setName(codedNames[i]!);
            menu.setName(codedNames[i]!);

            // Assert
            expect(item.getName(), codedNames[i]).toBe(names[i]);
            expect(item.getMnemonic(), codedNames[i]).toBe(mnemonics[i]);
            expect(item.getAccelerator(), codedNames[i]).toBe(accelerators[i]);
            expect(menu.getName(), codedNames[i]).toBe(names[i]);
            expect(menu.getMnemonic(), codedNames[i]).toBe(mnemonics[i]);
            expect(menu.getAccelerator(), codedNames[i]).toBe(accelerators[i]);
        }
    });

    it("given_newItem_when_readingIt_then_hasNoNameNorCommand", () => {
        // 1. Arrange
        const item = new WidgetMenuItem(null);

        // Action / Assert
        expect(item.getName()).toBe("No Name");
        expect(item.getCommandName()).toBe("IDC_NO_COMMAND");
        expect(item.isSeparator()).toBe(false);
        expect(item.isCheckable()).toBe(false);
        expect(item.isChecked()).toBe(false);
        expect(item.isGrayed()).toBe(false);
    });

    it("given_modifiers_when_addingThem_then_setTheStateAndTheCommandOfTheItem", () => {
        // 1. Arrange
        const unchecked = new WidgetMenuItem(null);
        const checked = new WidgetMenuItem(null);
        const grayed = new WidgetMenuItem(null);
        const separator = new WidgetMenuItem(null);

        // Action
        // The state modifiers do not replace the command
        unchecked.addModifier("IDC_WIREFRAME_RENDER");
        unchecked.addModifier("UNCHECKED");
        checked.addModifier("CHECKED");
        checked.addModifier("IDC_SURFACE_RENDER");
        grayed.addModifier("IDC_PHONG_RENDER");
        grayed.addModifier("GRAYED");
        separator.addModifier("SEPARATOR");

        // Assert
        expect(unchecked.getCommandName()).toBe("IDC_WIREFRAME_RENDER");
        expect(unchecked.isCheckable()).toBe(true);
        expect(unchecked.isChecked()).toBe(false);
        expect(checked.getCommandName()).toBe("IDC_SURFACE_RENDER");
        expect(checked.isCheckable()).toBe(true);
        expect(checked.isChecked()).toBe(true);
        expect(grayed.getCommandName()).toBe("IDC_PHONG_RENDER");
        expect(grayed.isGrayed()).toBe(true);
        expect(grayed.isCheckable()).toBe(false);
        expect(separator.isSeparator()).toBe(true);
        expect(separator.getCommandName()).toBe("IDC_NO_COMMAND");
    });

    it("given_menuTree_when_printingIt_then_indentsEachLevel", () => {
        // 1. Arrange
        const file = new WidgetMenu(null);
        file.setName("&File");
        const open = new WidgetMenuItem(null);
        open.setName("&Open\tCtrl+O");
        const separator = new WidgetMenuItem(null);
        separator.addModifier("SEPARATOR");
        const recent = new WidgetMenu(null);
        recent.setName("Recent");
        const last = new WidgetMenuItem(null);
        last.setName("last.ray");
        recent.addChild(last);
        file.addChild(open);
        file.addChild(separator);
        file.addChild(recent);

        // Action
        const text = file.toString();

        // Assert
        expect([...file.getChildren()]).toEqual([open, separator, recent]);
        expect(text).toBe(
            'Menu "File"\n' +
                '   - MenuItem "Open"\n' +
                "   - MenuItem --- SEPARATOR ---\n" +
                '  Menu "Recent"\n' +
                '     - MenuItem "last.ray"\n',
        );
        expect(open.toString()).toBe(' - MenuItem "Open"\n');
    });
});
