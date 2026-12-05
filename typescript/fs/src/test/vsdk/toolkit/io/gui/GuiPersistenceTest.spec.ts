import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { WidgetButtonGroup } from "@vitral/base/vsdk/toolkit/gui/widget/WidgetButtonGroup";
import { GuiPersistence, type GuiPersistenceImageReader } from "@vitral/base/vsdk/toolkit/io/gui/GuiPersistence";
import { VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

/**
Translation of the test of the shared GUI definition of
`java/base/src/test/vsdk/toolkit/io/gui/GuiPersistenceTest.java`; the rest of
that class is translated in the base package. The icons of the definition are
GIF files, which Java's base library can not read: no image is read here.
*/
describe("GuiPersistenceTest", () => {
    const noImages: GuiPersistenceImageReader = {
        importRGBA: (path: string) => Promise.reject(new Error("Can not read " + path)),
        importRGB: (path: string) => Promise.reject(new Error("Can not read " + path)),
    };

    it("given_sharedEnglishDefinition_when_importingIt_then_readsItsMenusCommandsAndMessages", async () => {
        // 1. Arrange
        const source = fs.readFileSync(VITRAL_REPOSITORY_ROOT + "/etc/gui/english.json", "utf8");
        const consoleError = console.error;
        console.error = () => {};

        // Action
        let widget;
        try {
            widget = await GuiPersistence.importAquynzaGui(source, VITRAL_REPOSITORY_ROOT, noImages);
        } finally {
            console.error = consoleError;
        }

        // Assert
        expect(widget.getMenubar()!.getName()).toBe("GLOBAL");
        expect(widget.getCommandByName("IDC_FILE_QUIT")!.getName()).toBe("Exit");
        expect(widget.getPopup("ESCENA")).not.toBeNull();
        expect(widget.getPopup("File")).not.toBeNull();
        expect(widget.getButtonGroup("GLOBAL")!.getDirection()).toBe(WidgetButtonGroup.HORIZONTAL);
        expect(widget.getMessage("IDM_VIEW_MENU")).toBe("View");
    });
});
