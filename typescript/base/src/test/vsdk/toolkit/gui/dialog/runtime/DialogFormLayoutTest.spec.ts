// Port of java/base/src/test/vsdk/toolkit/gui/dialog/runtime/DialogFormLayoutTest.java
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { DialogFormLayout } from "vsdk/toolkit/gui/dialog/runtime/DialogFormLayout.js";
import { WidgetDialog, WidgetDialogElement } from "vsdk/toolkit/gui/widget/WidgetDialog.js";

function element(kind: string, id: string, ...children: WidgetDialogElement[]): WidgetDialogElement {
    return new WidgetDialogElement(kind, id, id + "Label", id + "Binding", id + "Action", children);
}

/**
Exercises the form logic shared by the dialog hosts.
*/
describe("DialogFormLayoutTest", () => {
    it("given_nestedRowsAndColumns_when_flattened_then_inputsAndButtonsInOrder", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        dialog.addElement(
            element(
                "column",
                "c",
                element("textInput", "name"),
                element("row", "r", element("button", "ok"), element("button", "cancel")),
            ),
        );
        dialog.addElement(element("textInput", "path"));

        // Action
        const leaves = DialogFormLayout.flattenFormElements(dialog);

        // Assert
        expect(leaves.map((e) => e.getId())).toEqual(["name", "ok", "cancel", "path"]);
    });

    it("given_unsupportedElement_when_flattened_then_throws", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        dialog.addElement(element("row", "r", element("slider", "s")));

        // Action / Assert
        expect(() => DialogFormLayout.flattenFormElements(dialog)).toThrow(IllegalArgumentException);
        expect(() => DialogFormLayout.flattenFormElements(dialog)).toThrow("Unsupported form element: slider");
    });

    it("given_fileChoosers_when_filtersCollected_then_onlyTheirFileFilters", () => {
        // 1. Arrange
        const dialog = new WidgetDialog();
        dialog.addElement(
            element(
                "fileChooser",
                "open",
                new WidgetDialogElement("fileFilter", "f1", "Images", "png", null, []),
                element("label", "ignored"),
                new WidgetDialogElement("fileFilter", "f2", "Scenes", "json", null, []),
            ),
        );
        dialog.addElement(element("fileFilter", "outside"));

        // Action
        const filters = DialogFormLayout.collectFileFilters(dialog);

        // Assert
        expect(filters).toHaveLength(2);
        expect(filters[0]!.description()).toBe("Images (*.png)");
        expect(filters[1]!.accepts("scene.json", false)).toBe(true);
        expect(filters[1]!.accepts("scene.png", false)).toBe(false);
    });
});
