import { describe, expect, it } from "vitest";
import { InformationDialog } from "vsdk/toolkit/gui/dialog/InformationDialog.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/dialog/InformationDialogTest.java`.
An information dialog pops up and down with an animation parameter from 0
(closed) to 1 (fully displayed).
*/
describe("InformationDialogTest", () => {
    it("given_newDialog_when_readingIt_then_isOpeningAnEmptyDialog", () => {
        // 1. Arrange
        const dialog = new InformationDialog();

        // Action / Assert
        expect(dialog.getTitle()).toBe("Empty dialog");
        expect(dialog.getContents()).toBe("Empty contents");
        expect(dialog.getAnimationParameter()).toBe(0.0);
        expect(dialog.getAnimationDelta()).toBe(0.1);
        expect(dialog.getDialogState()).toBe(InformationDialog.OPENING);
        expect(dialog.getDialogIcons().size()).toBe(0);
    });

    it("given_animationParameters_when_settingThem_then_areClampedAndEndTheAnimation", () => {
        // 1. Arrange
        const dialog = new InformationDialog();
        dialog.setTitle("Help");
        dialog.setContents("Press F1");
        dialog.setAnimationDelta(0.25);

        // Action / Assert
        // Inside the range, the state does not change
        dialog.setAnimationParameter(0.5);
        expect(dialog.getAnimationParameter()).toBe(0.5);
        expect(dialog.getDialogState()).toBe(InformationDialog.OPENING);
        // Above the range the dialog is fully displayed
        dialog.setAnimationParameter(1.25);
        expect(dialog.getAnimationParameter()).toBe(1.0);
        expect(dialog.getDialogState()).toBe(InformationDialog.NORMAL);
        // Below it, closed
        dialog.setDialogState(InformationDialog.CLOSING);
        dialog.setAnimationParameter(-0.25);
        expect(dialog.getAnimationParameter()).toBe(0.0);
        expect(dialog.getDialogState()).toBe(InformationDialog.CLOSED);
        expect(dialog.getTitle()).toBe("Help");
        expect(dialog.getContents()).toBe("Press F1");
        expect(dialog.getAnimationDelta()).toBe(0.25);
    });
});
