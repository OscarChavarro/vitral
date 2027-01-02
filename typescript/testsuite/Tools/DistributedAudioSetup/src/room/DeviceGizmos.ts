import {
    Gizmo2DDrawList,
    InputGizmo2DPainter,
    KeyEvent,
    Matrix4x4d,
    RotateGizmo,
    RotateGizmo2DPainter,
    RotateGizmoInteractionTechnique,
    TranslateGizmo,
    TranslateGizmo2DPainter,
    TranslateGizmoInteractionTechnique,
    ViewportElementScaler,
    type Camera,
    type InputGizmo,
    type MouseEvent as SurfaceMouseEvent,
} from "@vitral/base";
import { WebGLGizmo3DDrawListRenderer, type WebGLGizmo2DDrawListRenderer } from "@vitral/webgl";
import type { PlacedModel, PlacedPose } from "./PlacedModel";

export type GizmoKind = "translate" | "rotate";

/**
The gizmos that move and turn the selected device or set of microphones, as the ones of the Scene Editor: their handles
are dragged, and the numbers of their boxes, in meters and in degrees, can be typed. The gizmo is placed over its
target before each event and each frame, because it follows the target and the camera. Its events are in pixels of the
surface.
*/
export class DeviceGizmos {
    /** Relative to the size of the gizmos of the Scene Editor: the handles are out of a loudspeaker */
    private static readonly ENLARGEMENT = 1.7;

    private readonly translateGizmo: TranslateGizmo;
    private readonly rotateGizmo: RotateGizmo;
    private readonly translateTechnique: TranslateGizmoInteractionTechnique;
    private readonly rotateTechnique: RotateGizmoInteractionTechnique;
    private readonly scaler = new ViewportElementScaler();
    private kind: GizmoKind | null = null;
    private target: PlacedModel | null = null;
    private dragging = false;
    /** The pose of the target before the drag */
    private start: PlacedPose | null = null;

    /** @param placed called when the user has left the target in other pose, with the one that it had */
    public constructor(
        private readonly camera: Camera,
        private readonly placed: (target: PlacedModel, before: PlacedPose) => void = () => undefined,
    ) {
        this.translateGizmo = new TranslateGizmo(camera);
        this.rotateGizmo = new RotateGizmo(camera);
        for (const gizmo of [this.translateGizmo, this.rotateGizmo]) {
            gizmo.setBaseApparentSizeInPixels(
                Math.round(DeviceGizmos.ENLARGEMENT * gizmo.getBaseApparentSizeInPixels()),
            );
        }
        this.translateTechnique = new TranslateGizmoInteractionTechnique(this.translateGizmo);
        this.rotateTechnique = new RotateGizmoInteractionTechnique(this.rotateGizmo);
    }

    /** The gizmo that is shown, or null for none */
    public setKind(newKind: GizmoKind | null): void {
        this.cancelEditing();
        this.endDrag();
        this.kind = newKind;
    }

    /** What is manipulated, or null */
    public setTarget(newTarget: PlacedModel | null): void {
        if (newTarget !== this.target) {
            this.cancelEditing();
            this.dragging = false;
            this.start = null;
            this.target = newTarget;
        }
    }

    public isVisible(): boolean {
        return this.kind !== null && this.target !== null;
    }

    /** @returns whether the pointer is over a handle */
    public processMouseMovedEvent(event: SurfaceMouseEvent): boolean {
        if (!this.place()) {
            return false;
        }
        const technique = this.getTechnique();
        technique.processMouseMovedEvent(event);
        return technique.isActive();
    }

    /** @returns whether a handle was taken: then the gizmo has the events until the release */
    public processMousePressedEvent(event: SurfaceMouseEvent): boolean {
        this.dragging = this.processMouseMovedEvent(event);
        if (this.dragging) {
            this.start = this.target!.getPose();
            this.getTechnique().processMousePressedEvent(event);
        }
        return this.dragging;
    }

    /** @returns whether the event is for the gizmo */
    public processMouseDraggedEvent(event: SurfaceMouseEvent): boolean {
        if (this.dragging && this.place() && this.getTechnique().processMouseDraggedEvent(event)) {
            this.apply();
        }
        return this.dragging;
    }

    /** @returns whether the event is for the gizmo */
    public processMouseReleasedEvent(event: SurfaceMouseEvent): boolean {
        const wasDragging = this.dragging;
        if (wasDragging && this.place()) {
            this.getTechnique().processMouseReleasedEvent(event);
        }
        this.endDrag();
        return wasDragging;
    }

    /** Leaves the target where it is, when the release does not arrive */
    public endDrag(): void {
        const { start, target } = this;
        this.dragging = false;
        this.start = null;
        if (start !== null && target !== null) {
            this.placed(target, start);
        }
    }

    /** Edits the numbers of the gizmo, or moves it with the keys of its axes. @returns whether it used the key */
    public processKeyPressedEvent(event: KeyEvent): boolean {
        if (!this.place()) {
            return false;
        }
        const technique = this.getTechnique();
        const before = this.target!.getPose();
        const isForTheNumbers = technique.isInputGizmoKey(event);
        const hasChanged = technique.processKeyPressedEvent(event);
        if (hasChanged) {
            this.apply();
            this.placed(this.target!, before);
        }
        return isForTheNumbers || hasChanged;
    }

    /**
    Draws the gizmo over what is drawn, with its texts.
    @param pixelRatio pixels of the surface for each pixel of the page
    @param bottom height, in pixels of the surface, where the boxes of numbers end
    */
    public async draw(
        gl: WebGL2RenderingContext,
        overlay: WebGLGizmo2DDrawListRenderer,
        pixelRatio: number,
        bottom: number,
    ): Promise<void> {
        this.scaler.setScreenResolution(
            pixelRatio * this.scaler.getReferenceWidthInPixels(),
            pixelRatio * this.scaler.getReferenceHeightInPixels(),
        );
        this.translateGizmo.applyScale(this.scaler);
        this.rotateGizmo.applyScale(this.scaler);
        if (!this.place()) {
            return;
        }
        const texts = new Gizmo2DDrawList();
        let numbers: InputGizmo;
        gl.clear(gl.DEPTH_BUFFER_BIT);
        if (this.kind === "translate") {
            await WebGLGizmo3DDrawListRenderer.drawTranslateGizmo(gl, this.translateGizmo, this.camera);
            TranslateGizmo2DPainter.paintLabels(texts, this.translateGizmo, this.camera, this.scaler);
            numbers = this.translateGizmo.getInputGizmo();
        } else {
            await WebGLGizmo3DDrawListRenderer.drawRotateGizmo(gl, this.rotateGizmo, this.camera);
            RotateGizmo2DPainter.paintArcLabel(texts, this.rotateGizmo, this.camera, this.scaler);
            numbers = this.rotateGizmo.getInputGizmo();
        }
        const width = this.camera.getViewportXSize();
        const height = this.camera.getViewportYSize();
        InputGizmo2DPainter.paint(texts, numbers, width, bottom, this.scaler, overlay.getLabelImageCache());
        await overlay.draw(gl, texts, 0, 0, width, height, width, height);
    }

    private getTechnique(): TranslateGizmoInteractionTechnique | RotateGizmoInteractionTechnique {
        return this.kind === "translate" ? this.translateTechnique : this.rotateTechnique;
    }

    /** Puts the gizmo over its target. @returns whether there are both */
    private place(): boolean {
        if (this.kind === null || this.target === null) {
            return false;
        }
        const position = this.target.getPosition();
        if (this.kind === "translate") {
            this.translateGizmo.setTransformationMatrix(new Matrix4x4d().withTranslation(position));
        } else {
            this.rotateGizmo.setTransformationMatrix(this.target.getRotation().withTranslation(position));
        }
        return true;
    }

    /** Takes the target to the gizmo */
    private apply(): void {
        if (this.kind === "translate") {
            this.target!.setPosition(this.translateGizmo.getPosition());
        } else {
            this.target!.setRotation(this.rotateGizmo.getTransformationMatrix().withoutTranslation());
        }
    }

    private cancelEditing(): void {
        if (this.place()) {
            (this.kind === "translate" ? this.translateGizmo : this.rotateGizmo).getInputGizmo().cancelEditing();
        }
    }
}
