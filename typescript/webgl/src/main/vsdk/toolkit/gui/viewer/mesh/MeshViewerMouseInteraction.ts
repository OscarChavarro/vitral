import type { ViewerCameraInteraction } from "../common/ViewerCameraInteraction.js";

/**
The mouse bindings of `MeshAssetViewer`, from the
`MeshMouseInteractionTechniques` of `java/testsuite/Jogl4Examples/MeshExample`:
every pointer and wheel event goes to the camera controller, which orbits the
view.
*/
export class MeshViewerMouseInteraction {
    public constructor(private readonly cameraController: ViewerCameraInteraction) {}

    public processPointerDownEvent(event: PointerEvent, canvas: HTMLCanvasElement): boolean {
        return this.cameraController.processPointerDown(event, canvas);
    }

    public processPointerUpEvent(): boolean {
        return this.cameraController.processPointerUp();
    }

    public processPointerMoveEvent(event: PointerEvent, canvas: HTMLCanvasElement): boolean {
        return this.cameraController.processPointerMove(event, canvas);
    }

    public processMouseWheelEvent(event: WheelEvent, canvas: HTMLCanvasElement): boolean {
        return this.cameraController.processWheel(event, canvas);
    }
}
