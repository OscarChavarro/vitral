import type { MeshViewerModel } from "./MeshViewerModel.js";

/**
The animation of `MeshAssetViewer`, from the `AnimationController` of
`java/testsuite/Jogl4Examples/MeshExample`: once a second it ages the ray
gizmo and repaints the view.
*/
export class MeshViewerAnimationController {
    private static readonly TICK_PERIOD_MILLISECONDS = 1000;

    private timerId: ReturnType<typeof setInterval> | null = null;

    public start(model: MeshViewerModel, repaint: () => void): void {
        if (this.timerId !== null) {
            return;
        }
        this.timerId = setInterval(() => {
            model.getRayGizmo().update();
            repaint();
        }, MeshViewerAnimationController.TICK_PERIOD_MILLISECONDS);
    }

    public stop(): void {
        if (this.timerId !== null) {
            clearInterval(this.timerId);
            this.timerId = null;
        }
    }
}
