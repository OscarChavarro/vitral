import { KeyEvent, RayGizmoInteractionTechniques } from "@vitral/base";
import type { WebKeyEvent } from "../../WebSystem.js";
import type { ViewerCameraInteraction } from "../common/ViewerCameraInteraction.js";
import type { ViewerRendererConfigurationInteraction } from "../common/ViewerRendererConfigurationInteraction.js";
import type { MeshViewerModel } from "./MeshViewerModel.js";

/**
The keyboard bindings of `MeshAssetViewer`, from the
`MeshKeyboardInteractionTechniques` of `java/testsuite/Jogl4Examples/MeshExample`:
`[I]` prints the renderer configuration, `r`/`R` drive the ray gizmo, and the
other keys go to the camera controller and to the renderer configuration
controller, in Java's order.

The escape key is not handled: it is left to the host, which may use it to
leave the viewer. The ray gizmo techniques work over Vitral `KeyEvent`s, as
Java's do, and the rest over the normalized `WebKeyEvent`, so the viewer gives
both views of the key press.
*/
export class MeshViewerKeyboardInteraction {
    private readonly rayGizmoTechniques: RayGizmoInteractionTechniques;

    public constructor(
        private readonly model: MeshViewerModel,
        private readonly cameraController: ViewerCameraInteraction,
        private readonly qualityController: ViewerRendererConfigurationInteraction,
    ) {
        this.rayGizmoTechniques = new RayGizmoInteractionTechniques(
            model.getRayGizmo(),
            KeyEvent.KEY_r,
            KeyEvent.KEY_R,
        );
    }

    public processKeyPressedEvent(event: WebKeyEvent, keyEvent: KeyEvent): boolean {
        if (event.keycode === "KEY_I") {
            console.log(this.model.getQualitySelection().toString());
            return true;
        }
        if (this.rayGizmoTechniques.processKeyPressedEvent(keyEvent)) {
            return true;
        }
        if (this.cameraController.processKeyPressed(event)) {
            return true;
        }
        return this.qualityController.processKeyPressedEvent(event);
    }

    public processKeyReleasedEvent(event: WebKeyEvent): boolean {
        return this.qualityController.processKeyReleasedEvent(event);
    }
}
