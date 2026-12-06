import { type Light, type Vector3Dd } from "@vitral/base";
import type { WebKeyEvent } from "../../WebSystem.js";
import type { ViewerCameraInteraction } from "../common/ViewerCameraInteraction.js";
import type { ViewerRendererConfigurationInteraction } from "../common/ViewerRendererConfigurationInteraction.js";
import type { Md2ViewerModel } from "./Md2ViewerModel.js";

/**
The keyboard bindings of `Md2AssetViewer`, from the
`KeyboardInteractionTechniques` of `java/testsuite/Jogl4Examples/MD2Example`:
`[1]` and `[2]` step back and forward through the animations of the mesh,
`[3]` and `[4]` cycle the object the XYZ keys move (the camera or a light),
`[I]` prints the renderer configuration, and `x`/`X`/`y`/`Y`/`z`/`Z` move the
selected light. Other keys go to the camera controller (unless they move a
light) and to the renderer configuration controller, in Java's order.

The escape key is not handled: it is left to the host, which may use it to
leave the viewer.
*/
export class Md2ViewerKeyboardInteraction {
    public static readonly DELTA_MOVEMENT = 10.0;

    public constructor(
        private readonly model: Md2ViewerModel,
        private readonly cameraController: ViewerCameraInteraction,
        private readonly qualityController: ViewerRendererConfigurationInteraction,
    ) {}

    public processKeyPressedEvent(keyEvent: WebKeyEvent): boolean {
        let handled = false;
        const md2Mesh = this.model.getMd2Mesh();
        const animStartEnd: Int16Array = new Int16Array(2);
        const movesLight = Md2ViewerKeyboardInteraction.isMovementKey(keyEvent) && this.model.getSelectedObject() >= 0;

        if (keyEvent.keycode === "KEY_1") {
            md2Mesh.returnStartEndAnim(md2Mesh.getCurrentAnimationInd(), animStartEnd);
            if (md2Mesh.getCurrentAnimationInd() === animStartEnd[0]) {
                md2Mesh.setCurrentAnimationInd(md2Mesh.getMaxAnimationInd());
            } else {
                md2Mesh.setCurrentAnimationInd(md2Mesh.getCurrentAnimationInd() - 1);
            }
            handled = true;
        } else if (keyEvent.keycode === "KEY_2") {
            md2Mesh.setCurrentAnimationInd(md2Mesh.getCurrentAnimationInd() + 1);
            handled = true;
        } else if (keyEvent.keycode === "KEY_3") {
            this.cycleSelectedObject(-1);
            handled = true;
        } else if (keyEvent.keycode === "KEY_4") {
            this.cycleSelectedObject(1);
            handled = true;
        } else if (keyEvent.keycode === "KEY_I") {
            console.log(this.model.getQualitySelection().toString());
            handled = true;
        } else if (movesLight) {
            this.moveSelectedLight(keyEvent);
            handled = true;
        }
        if (!movesLight && this.cameraController.processKeyPressed(keyEvent)) {
            handled = true;
        }
        if (this.qualityController.processKeyPressedEvent(keyEvent)) {
            handled = true;
        }
        return handled;
    }

    public processKeyReleasedEvent(keyEvent: WebKeyEvent): boolean {
        const cameraRepaint: boolean = this.cameraController.processKeyReleased(keyEvent);
        const qualityRepaint: boolean = this.qualityController.processKeyReleasedEvent(keyEvent);
        return cameraRepaint || qualityRepaint;
    }

    public static isMovementKey(keyEvent: WebKeyEvent): boolean {
        return ["KEY_x", "KEY_X", "KEY_y", "KEY_Y", "KEY_z", "KEY_Z"].includes(keyEvent.keycode);
    }

    private cycleSelectedObject(direction: number): void {
        const totalObjects: number = this.model.getLights().length + 1;
        let next: number = (this.model.getSelectedObject() + 1 + direction) % totalObjects;
        if (next < 0) {
            next += totalObjects;
        }
        this.model.setSelectedObject(next - 1);
    }

    private moveSelectedLight(keyEvent: WebKeyEvent): void {
        const lights: Light[] = this.model.getLights();
        const selectedLight: Light | undefined = lights[this.model.getSelectedObject()];
        if (selectedLight === undefined) {
            return;
        }
        const d = Md2ViewerKeyboardInteraction.DELTA_MOVEMENT;
        const p: Vector3Dd = selectedLight.getPosition();
        const moved: Record<string, Vector3Dd> = {
            KEY_x: p.withX(p.x() - d),
            KEY_X: p.withX(p.x() + d),
            KEY_y: p.withY(p.y() - d),
            KEY_Y: p.withY(p.y() + d),
            KEY_z: p.withZ(p.z() - d),
            KEY_Z: p.withZ(p.z() + d),
        };
        const position = moved[keyEvent.keycode];
        if (position !== undefined) {
            selectedLight.setPosition(position);
        }
    }
}
