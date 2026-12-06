//=   previous "JoglView" class at SceneEditorApplication example).         =

import {
    Camera,
    CameraControlGizmo2DPainter,
    Gizmo2DDrawList,
    Gizmo3DDrawList,
    InputGizmo2DPainter,
    Matrix4x4d,
    ReferenceFrameGizmo,
    ReferenceFrameGizmo2DPainter,
    RotateGizmo2DPainter,
    TranslateGizmo2DPainter,
    Viewport,
    ViewportDecorationPainter,
    type CameraControlGizmo,
    type InputGizmo,
    type LabelImageProvider,
    type RendererConfiguration,
    type RotateGizmo,
    type TranslateGizmo,
    type ViewportElementScaler,
    type ViewportSet,
} from "@vitral/base";
import { WebGLCameraControlGizmoRenderer } from "../WebGLCameraControlGizmoRenderer.js";
import { WebGLGizmo2DDrawListRenderer } from "../WebGLGizmo2DDrawListRenderer.js";
import { WebGLGizmo3DDrawListRenderer } from "../WebGLGizmo3DDrawListRenderer.js";

/**
Port of `vsdk.toolkit.render.jogl.viewport.Jogl4ViewportWindow`.

WebGL presentation of one `Viewport` of a `ViewportSet`: grid, reference base,
title and gizmo labels. It holds the WebGL/image resources needed for that
drawing, and reads everything else (cameras, areas, selection) from the
injected model. It does not depend on the DOM: user interaction is processed
by the application, and label images are provided by the injected
`LabelImageProvider`. Drawing is asynchronous, as every WebGL renderer of the
toolkit is.
*/
export class WebGLViewportWindow {
    private readonly viewportSet: ViewportSet;
    private readonly viewport: Viewport;
    private readonly referenceFrameGizmo: ReferenceFrameGizmo = new ReferenceFrameGizmo();
    // Presentations of the 2D primitives (labels, input gizmo) drawn over
    // this viewport, one for each list drawn in a frame, as each one keeps
    // the label images of its list
    private readonly titleOverlay: WebGLGizmo2DDrawListRenderer;
    private readonly referenceFrameOverlay: WebGLGizmo2DDrawListRenderer;
    private readonly translateGizmoOverlay: WebGLGizmo2DDrawListRenderer;
    private readonly rotateGizmoOverlay: WebGLGizmo2DDrawListRenderer;
    private readonly inputGizmoOverlay: WebGLGizmo2DDrawListRenderer;
    private readonly cameraControlGizmoOverlay: WebGLGizmo2DDrawListRenderer;

    // Each WebGLViewportWindow can call a different visualization algorithm
    public static readonly RENDER_MODE_ZBUFFER: number = Viewport.RENDER_MODE_Z_BUFFER;
    public static readonly RENDER_MODE_RAYTRACING: number = Viewport.RENDER_MODE_RAYTRACING;

    public constructor(viewportSet: ViewportSet, viewport: Viewport, labelImageProvider: LabelImageProvider) {
        this.viewportSet = viewportSet;
        this.viewport = viewport;
        this.titleOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
        this.referenceFrameOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
        this.translateGizmoOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
        this.rotateGizmoOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
        this.inputGizmoOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
        this.cameraControlGizmoOverlay = new WebGLGizmo2DDrawListRenderer(labelImageProvider);
    }

    public getViewport(): Viewport {
        return this.viewport;
    }

    public getRenderMode(): number {
        return this.viewport.getRenderMode();
    }

    public getViewportStartX(): number {
        return this.viewport.getPixelStartX();
    }

    public getViewportStartY(): number {
        return this.viewport.getPixelStartY();
    }

    public getViewportSizeX(): number {
        return this.viewport.getPixelSizeX();
    }

    public getViewportSizeY(): number {
        return this.viewport.getPixelSizeY();
    }

    public isSelected(): boolean {
        return this.viewportSet.isSelected(this.viewport);
    }

    public isActive(): boolean {
        return this.viewport.isActive();
    }

    public getCamera(): Camera {
        return this.viewport.getActiveCamera();
    }

    public getRendererConfiguration(): RendererConfiguration {
        return this.viewport.getRendererConfiguration();
    }

    /**
    Draws the reference frame gizmo at the lower left corner of the viewport.
    Its size, line width and labels follow the screen resolution (see
    `ViewportElementScaler`), so it keeps a similar apparent size.
    */
    public async drawReferenceBase(gl: WebGL2RenderingContext): Promise<void> {
        const elementScaler: ViewportElementScaler = this.viewportSet.getElementScaler();

        this.referenceFrameGizmo.applyScale(elementScaler);

        const cameraRotation: Matrix4x4d = this.viewport.getActiveCamera().getRotation();
        const labels = new Gizmo2DDrawList();

        await WebGLGizmo3DDrawListRenderer.drawReferenceFrameGizmo(
            gl,
            this.referenceFrameGizmo,
            cameraRotation,
            this.viewport.getPixelStartX(),
            this.viewport.getPixelStartY(),
        );
        ReferenceFrameGizmo2DPainter.paintLabels(
            labels,
            this.referenceFrameGizmo,
            cameraRotation,
            this.viewport.getPixelSizeY(),
            elementScaler,
        );
        await this.drawOverlay(gl, this.referenceFrameOverlay, labels);
    }

    /**
    Draws 2D primitives (in pixels from the upper left corner of this
    viewport) over this viewport.
    */
    private async drawOverlay(
        gl: WebGL2RenderingContext,
        overlay: WebGLGizmo2DDrawListRenderer,
        list: Gizmo2DDrawList,
    ): Promise<void> {
        await overlay.draw(
            gl,
            list,
            this.viewport.getPixelStartX(),
            this.viewport.getPixelStartY(),
            this.viewport.getPixelSizeX(),
            this.viewport.getPixelSizeY(),
            this.viewportSet.getSizeXInPixels(),
            this.viewportSet.getSizeYInPixels(),
        );
    }

    private async drawGridRectangle(gl: WebGL2RenderingContext): Promise<void> {
        const grid = new Gizmo3DDrawList();

        ViewportDecorationPainter.paintGrid(grid, this.viewport.getActiveCamera());
        gl.enable(gl.DEPTH_TEST);
        await WebGLGizmo3DDrawListRenderer.draw(gl, grid, this.viewport.getActiveCamera().calculateProjectionMatrix());
    }

    public toggleGrid(): void {
        this.viewport.toggleGrid();
    }

    public async drawGrid(gl: WebGL2RenderingContext): Promise<void> {
        //- Draw reference grid plane -------------------------------------
        if (this.viewport.isShowGrid()) await this.drawGridRectangle(gl);
    }

    /**
    Deletes the WebGL resources (label textures) of this window.
    @param gl WebGL context about to be discarded
    */
    public disposeGlResources(gl: WebGL2RenderingContext): void {
        this.titleOverlay.disposeGlResources(gl);
        this.referenceFrameOverlay.disposeGlResources(gl);
        this.translateGizmoOverlay.disposeGlResources(gl);
        this.rotateGizmoOverlay.disposeGlResources(gl);
        this.inputGizmoOverlay.disposeGlResources(gl);
        this.cameraControlGizmoOverlay.disposeGlResources(gl);
    }

    /**
    Forgets the label textures, because the context that owned them is
    gone; they are created again when needed.
    */
    public invalidateGlResources(): void {
        this.titleOverlay.invalidateGlResources();
        this.referenceFrameOverlay.invalidateGlResources();
        this.translateGizmoOverlay.invalidateGlResources();
        this.rotateGizmoOverlay.invalidateGlResources();
        this.inputGizmoOverlay.invalidateGlResources();
        this.cameraControlGizmoOverlay.invalidateGlResources();
    }

    /**
    Draws the title of the viewport at its upper left corner (see
    `ViewportDecorationPainter.paintTitle`).
    @param gl WebGL context
    */
    public async drawTitle(gl: WebGL2RenderingContext): Promise<void> {
        const title = new Gizmo2DDrawList();

        ViewportDecorationPainter.paintTitle(
            title,
            this.viewportSet,
            this.viewport,
            this.titleOverlay.getLabelImageCache(),
        );
        await this.drawOverlay(gl, this.titleOverlay, title);
    }

    /**
    Draws a camera control gizmo (ViewCube) as a HUD over this viewport, with
    the labels of its faces. The gizmo must be already placed in this
    viewport (see `CameraControlGizmo.placeInViewport`).
    @param gl WebGL context
    @param gizmo the gizmo
    */
    public async drawCameraControlGizmo(gl: WebGL2RenderingContext, gizmo: CameraControlGizmo): Promise<void> {
        const elementScaler: ViewportElementScaler = this.viewportSet.getElementScaler();
        const labels = new Gizmo2DDrawList();

        await WebGLCameraControlGizmoRenderer.draw(
            gl,
            gizmo,
            this.viewport.getPixelStartX(),
            this.viewport.getPixelStartY(),
            this.viewport.getPixelSizeY(),
            elementScaler.scaleLength(1.0),
        );
        CameraControlGizmo2DPainter.paintLabels(labels, gizmo, elementScaler);
        await this.drawOverlay(gl, this.cameraControlGizmoOverlay, labels);
    }

    /**
    Draws the labels of the axes of a translate gizmo next to their tips
    (see `TranslateGizmo2DPainter.paintLabels`).
    @param gl WebGL context
    @param gizmo the gizmo
    */
    public async drawLabelsForTranslateGizmo(gl: WebGL2RenderingContext, gizmo: TranslateGizmo): Promise<void> {
        const labels = new Gizmo2DDrawList();

        TranslateGizmo2DPainter.paintLabels(
            labels,
            gizmo,
            this.viewport.getActiveCamera(),
            this.viewportSet.getElementScaler(),
        );
        await this.drawOverlay(gl, this.translateGizmoOverlay, labels);
    }

    /**
    Draws the label with the angle, in degrees, of the rotation arc of a
    rotate gizmo (if it is showing one), next to the middle of the arc and
    with its color (see `RotateGizmo2DPainter.paintArcLabel`).
    @param gl WebGL context
    @param gizmo the gizmo
    */
    public async drawLabelForRotateGizmoArc(gl: WebGL2RenderingContext, gizmo: RotateGizmo): Promise<void> {
        const labels = new Gizmo2DDrawList();

        RotateGizmo2DPainter.paintArcLabel(
            labels,
            gizmo,
            this.viewport.getActiveCamera(),
            this.viewportSet.getElementScaler(),
        );
        await this.drawOverlay(gl, this.rotateGizmoOverlay, labels);
    }

    /**
    Draws an input gizmo (numeric boxes the user can edit) at the lower right
    corner of the viewport (see `InputGizmo2DPainter`).
    @param gl WebGL context
    @param gizmo the gizmo
    */
    public async drawInputGizmo(gl: WebGL2RenderingContext, gizmo: InputGizmo): Promise<void> {
        const list = new Gizmo2DDrawList();

        InputGizmo2DPainter.paint(
            list,
            gizmo,
            this.viewport.getPixelSizeX(),
            this.viewport.getPixelSizeY(),
            this.viewportSet.getElementScaler(),
            this.inputGizmoOverlay.getLabelImageCache(),
        );
        await this.drawOverlay(gl, this.inputGizmoOverlay, list);
    }
}
