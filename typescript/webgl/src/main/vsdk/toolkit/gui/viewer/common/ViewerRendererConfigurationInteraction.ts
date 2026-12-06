import { RendererConfigurationController, type RendererConfiguration } from "@vitral/base";
import type { WebKeyEvent } from "../../WebSystem.js";
import { WebKeyEventConversion } from "./WebKeyEventConversion.js";

/**
Feeds the key events of a viewer to a `RendererConfigurationController`
(the F1..F10 bindings and the shading type cycle of Vitral programs).
*/
export class ViewerRendererConfigurationInteraction {
    private readonly controller: RendererConfigurationController;

    public constructor(qualitySelection: RendererConfiguration) {
        this.controller = new RendererConfigurationController(qualitySelection);
    }

    public processKeyPressedEvent(keyEvent: WebKeyEvent): boolean {
        return this.controller.processKeyPressedEvent(WebKeyEventConversion.toVitralKeyEvent(keyEvent));
    }

    public processKeyReleasedEvent(keyEvent: WebKeyEvent): boolean {
        return this.controller.processKeyReleasedEvent(WebKeyEventConversion.toVitralKeyEvent(keyEvent));
    }
}
