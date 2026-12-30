import { MouseEvent as VitralMouseEvent, type CameraController } from "@vitral/base";
import { WebSystem, type WebKeyEvent } from "../../WebSystem.js";
import { WebKeyEventConversion } from "./WebKeyEventConversion.js";

/**
Feeds the browser events of a viewer's canvas to a
`vsdk.toolkit.gui.camera.CameraController`, as Java programs do through
`AwtSystem.awt2vsdkEvent`. The DOM has no separate drag event, so a pointer
move with a button held goes to `processMouseDraggedEvent` and any other
move to `processMouseMovedEvent`, the split AWT makes. Each handler answers
whether the view needs to be drawn again.
*/
export class ViewerCameraInteraction {
    public constructor(private readonly controller: CameraController) {}

    public getController(): CameraController {
        return this.controller;
    }

    public processPointerDown(event: PointerEvent, canvas: HTMLCanvasElement): boolean {
        return this.controller.processMousePressedEvent(WebSystem.toVitralMouseEvent(event, canvas));
    }

    public processPointerMove(event: PointerEvent, canvas: HTMLCanvasElement): boolean {
        const vitralEvent: VitralMouseEvent = WebSystem.toVitralMouseEvent(event, canvas);
        if (event.buttons !== 0) {
            return this.controller.processMouseDraggedEvent(vitralEvent);
        }
        return this.controller.processMouseMovedEvent(vitralEvent);
    }

    public processPointerUp(): boolean {
        return this.controller.processMouseReleasedEvent(new VitralMouseEvent());
    }

    public processWheel(event: WheelEvent, canvas: HTMLCanvasElement): boolean {
        return this.controller.processMouseWheelEvent(WebSystem.toVitralWheelEvent(event, canvas));
    }

    public processKeyPressed(webEvent: WebKeyEvent): boolean {
        return this.controller.processKeyPressedEvent(WebKeyEventConversion.toVitralKeyEvent(webEvent));
    }

    public processKeyReleased(webEvent: WebKeyEvent): boolean {
        return this.controller.processKeyReleasedEvent(WebKeyEventConversion.toVitralKeyEvent(webEvent));
    }
}
