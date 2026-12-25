import { describe, expect, it } from "vitest";
import { WidgetDialog, WidgetDialogElement } from "vsdk/toolkit/gui/widget/WidgetDialog.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetDialogTest.java`.
Java's `WidgetDialog.Element` is `WidgetDialogElement`, with read-only
properties instead of getters. Its children are a frozen copy; the elements
of the dialog are read-only by their type.
*/
describe("WidgetDialogTest", () => {
    function element(kind: string, action: string | null, ...children: WidgetDialogElement[]): WidgetDialogElement {
        return new WidgetDialogElement(kind, kind + "Id", kind + "Label", kind + "Binding", action, children);
    }

    it("given_newDialog_when_readingIt_then_isAnEmptyVerticalDialog", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();

        // Action / Assert
        expect(dialog.getOrientation()).toBe(WidgetDialog.ORIENTATION_VERTICAL);
        expect(dialog.isCollapsable()).toBe(false);
        expect(dialog.isModal()).toBe(false);
        expect(dialog.getElements()).toHaveLength(0);
        expect(dialog.getChildren()).toHaveLength(0);
        expect(dialog.getPendingCommandNames()).toHaveLength(0);
        expect(dialog.getPendingVariableNames()).toHaveLength(0);
        expect(dialog.getPendingDialogNames()).toHaveLength(0);
        expect(dialog.getPendingDialogRefNames()).toHaveLength(0);
    });

    it("given_nestedElements_when_findingThemByAction_then_searchesInDepth", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        const accept = element("button", "accept");
        const browse = element("button", "browse");
        const row = element("row", null, element("textInput", null), browse);
        dialog.addElement(element("column", null, row));
        dialog.addElement(accept);

        // Action / Assert
        expect(dialog.getElementByAction("browse")).toBe(browse);
        expect(dialog.getElementByAction("accept")).toBe(accept);
        expect(dialog.getElementByAction("cancel")).toBeNull();
        expect(dialog.getElements()).toHaveLength(2);
        expect(row.getKind()).toBe("row");
        expect(row.getId()).toBe("rowId");
        expect(row.getLabelKey()).toBe("rowLabel");
        expect(row.getBinding()).toBe("rowBinding");
        expect(row.getAction()).toBeNull();
        expect(row.getChildren()).toHaveLength(2);
        expect(row.getChildren()[1]).toBe(browse);
    });

    it("given_elementsAndTheirChildren_when_changingTheLists_then_theyAreReadOnly", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        const children: WidgetDialogElement[] = [];
        const row = new WidgetDialogElement("row", null, null, null, null, children);
        dialog.addElement(row);

        // Action
        // The element copies the list of its children
        children.push(element("button", "accept"));

        // Assert
        expect(row.getChildren()).toHaveLength(0);
        expect(() => (row.getChildren() as WidgetDialogElement[]).push(row)).toThrow(TypeError);
    });

    it("given_dialogWithPendingNames_when_printingIt_then_listsThem", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        dialog.setName("Options");
        dialog.setTitleKey("IDS_OPTIONS");
        dialog.setModal(true);
        dialog.setCollapsable(true);
        dialog.setOrientation(WidgetDialog.ORIENTATION_HORIZONTAL);
        dialog.getPendingCommandNames().push("IDC_ACCEPT");
        dialog.getPendingDialogRefNames().push("IDD_COLORS");
        dialog.getPendingVariableNames().push("radius");

        // Action
        const text = dialog.toString();

        // Assert
        expect(dialog.getName()).toBe("Options");
        expect(dialog.getTitleKey()).toBe("IDS_OPTIONS");
        expect(dialog.isModal()).toBe(true);
        expect(dialog.isCollapsable()).toBe(true);
        expect(dialog.getOrientation()).toBe(WidgetDialog.ORIENTATION_HORIZONTAL);
        expect(text).toBe(
            "    DIALOG: IDD_OPTIONS\n" +
                "    Commandname: IDC_ACCEPT\n" +
                "    DialogRefNames: IDD_COLORS\n" +
                "    VariableNames: radius\n",
        );
    });
});
