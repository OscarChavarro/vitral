import { describe, expect, it } from "vitest";
import { GuiViewerController } from "vsdk/toolkit/gui/controllers/GuiViewerController.js";

class IgnoringViewer extends GuiViewerController {}

class RecordingViewer extends GuiViewerController {
    public readonly calls: string[] = [];

    public override selectElement(elementName: string, type: string): void {
        this.calls.push("select " + elementName + " " + type);
    }
}

/**
The default commands of a viewer controller do nothing, and a viewer
overrides only the ones it understands.
*/
describe("GuiViewerControllerTest", () => {
    it("given_aViewerThatOverridesNothing_when_commandsArrive_then_theyAreIgnored", () => {
        // 1. Arrange
        const viewer = new IgnoringViewer();

        // Action
        const action = (): void => {
            viewer.selectElement("md2.glCommands.glCommand[5]", "Md2GlCommand");
            viewer.unselectAllElements();
        };

        // Assert
        expect(action).not.toThrow();
    });

    it("given_aViewerThatOverridesSelect_when_commandsArrive_then_onlySelectIsHandled", () => {
        // 1. Arrange
        const viewer = new RecordingViewer();

        // Action
        viewer.selectElement("md2.triangles.triangle[66]", "int[][]");
        viewer.unselectAllElements();

        // Assert
        expect(viewer.calls).toEqual(["select md2.triangles.triangle[66] int[][]"]);
    });
});
