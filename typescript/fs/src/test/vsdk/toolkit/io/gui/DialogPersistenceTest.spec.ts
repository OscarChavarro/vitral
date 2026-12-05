import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { Widget } from "@vitral/base/vsdk/toolkit/gui/widget/Widget";
import { DialogPersistence } from "@vitral/base/vsdk/toolkit/io/gui/DialogPersistence";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

/**
Translation of the test of the shared dialog definitions of
`java/base/src/test/vsdk/toolkit/io/gui/DialogPersistenceTest.java`; the rest
of that class is translated in the base package.
*/
describe("DialogPersistenceTest", () => {
    it("given_sharedDialogDefinitions_when_importingThem_then_addsTheDialogsToTheWidget", () => {
        // 1. Arrange
        const widget = new Widget();
        const source = fs.readFileSync(VITRAL_REPOSITORY_ROOT + "/etc/gui/dialogs.json", "utf8");

        // Action
        DialogPersistence.importDialogs(source, widget);

        // Assert
        const tangible = widget.getDialogById("tangible.connect")!;
        const selector = widget.getDialogById("scene.selector")!;
        const importDialog = widget.getDialogById("scene.import")!;
        expect(tangible).not.toBeNull();
        expect(tangible.getTitleKey()).toBe("IDM_TANGIBLE_INTERFACE_TITLE");
        expect(tangible.isModal()).toBe(true);
        expect(tangible.getElements().length).toBe(2);
        const field = tangible.getElements()[0]!;
        expect(field.kind).toBe("textInput");
        expect(field.binding).toBe("serviceUrl");
        expect(field.labelKey).toBe("IDM_TANGIBLE_INTERFACE_SERVER_PROMPT");
        expect(tangible.getElementByAction("cancel")!.id).toBe("cancel");
        expect(tangible.getElementByAction("missing")).toBeNull();
        expect(selector).not.toBeNull();
        expect(selector.isModal()).toBe(false);
        expect(importDialog).not.toBeNull();
        expect(importDialog.getElements()[0]!.children.length).toBe(6);
        expect(widget.getDialogById("missing")).toBeNull();
    });
});
