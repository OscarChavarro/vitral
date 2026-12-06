import {
    Gizmo3DDrawList,
    Matrix4x4d,
    ViewportDecorationPainter,
    type LabelImageProvider,
    type Viewport,
    type ViewportSet,
} from "@vitral/base";
import { WebGLGizmo3DDrawListRenderer } from "../WebGLGizmo3DDrawListRenderer.js";
import { WebGLViewportWindow } from "./WebGLViewportWindow.js";

/**
What the application draws inside each viewport (Java's nested interface
`Jogl4ViewportSetRenderer.ViewRenderer`).
*/
export interface WebGLViewRenderer {
    configureView(view: WebGLViewportWindow): void;
    drawView(gl: WebGL2RenderingContext, view: WebGLViewportWindow): Promise<void>;
}

/**
Port of `vsdk.toolkit.render.jogl.viewport.Jogl4ViewportSetRenderer`.

WebGL presentation of a `ViewportSet`: it activates the GL viewport of each
`Viewport`, draws the lines bordering them (highlighting the selected one)
and delegates the drawing of the scene inside each viewport to a
`WebGLViewRenderer`.

There is one renderer for each `ViewportSet`, so an application working with
several displays uses one renderer per display. The model is injected in the
constructor, and it is not modified by the rendering, except for the pixel
areas of the viewports, which depend on the GL surface size. Java's
`IdentityHashMap` is a `Map` (identity keys); drawing is asynchronous, as
every WebGL renderer of the toolkit is.
*/
export class WebGLViewportSetRenderer {
    private readonly viewportSet: ViewportSet;
    private readonly viewRenderer: WebGLViewRenderer;
    private readonly labelImageProvider: LabelImageProvider;
    private readonly windows: Map<Viewport, WebGLViewportWindow>;

    public constructor(
        viewportSet: ViewportSet,
        labelImageProvider: LabelImageProvider,
        viewRenderer: WebGLViewRenderer,
    ) {
        this.viewportSet = viewportSet;
        this.labelImageProvider = labelImageProvider;
        this.viewRenderer = viewRenderer;
        this.windows = new Map<Viewport, WebGLViewportWindow>();
    }

    public getViewportSet(): ViewportSet {
        return this.viewportSet;
    }

    /**
    @param viewport a viewport of the rendered set
    @return the WebGL window holding the drawing resources of the viewport
    */
    public getWindow(viewport: Viewport): WebGLViewportWindow {
        let window: WebGLViewportWindow | undefined = this.windows.get(viewport);

        if (window === undefined) {
            window = new WebGLViewportWindow(this.viewportSet, viewport, this.labelImageProvider);
            this.windows.set(viewport, window);
        }
        return window;
    }

    /**
    @return the window of the selected viewport, or null if the set is empty
    */
    public getSelectedWindow(): WebGLViewportWindow | null {
        const viewport: Viewport | null = this.viewportSet.getSelectedViewport();

        if (viewport === null) {
            return null;
        }
        return this.getWindow(viewport);
    }

    /**
    PRE: the GL viewport is set to the full set area.
    @param gl WebGL context
    @param fullScreenGuiMode true if the GUI is in full screen mode
    */
    public async draw(gl: WebGL2RenderingContext, fullScreenGuiMode: boolean): Promise<void> {
        this.forgetRemovedViewports();

        if (this.viewportSet.countActiveViewports() === 1 && fullScreenGuiMode) {
            await this.drawSelectedViewFullScreen(gl);
        } else {
            await this.drawMultipleViews(gl);
        }
    }

    /**
    Releases the WebGL resources of all the windows.
    @param gl WebGL context about to be discarded
    */
    public disposeGlResources(gl: WebGL2RenderingContext): void {
        for (const window of this.windows.values()) {
            window.disposeGlResources(gl);
        }
    }

    /**
    Forgets the WebGL resources of all the windows, because the context that
    owned them no longer exists (i.e. a new canvas). They are created again
    when needed.
    */
    public invalidateGlResources(): void {
        for (const window of this.windows.values()) {
            window.invalidateGlResources();
        }
    }

    private forgetRemovedViewports(): void {
        if (this.windows.size > this.viewportSet.getViewportCount()) {
            const kept: Set<Viewport> = new Set<Viewport>(this.viewportSet.getViewports());
            for (const viewport of [...this.windows.keys()]) {
                if (!kept.has(viewport)) {
                    this.windows.delete(viewport);
                }
            }
        }
    }

    private async drawMultipleViews(gl: WebGL2RenderingContext): Promise<void> {
        for (const viewport of this.viewportSet.getViewports()) {
            await this.drawBorder(gl, viewport);
        }

        for (const viewport of this.viewportSet.getViewports()) {
            if (!viewport.isActive()) {
                continue;
            }

            const view: WebGLViewportWindow = this.getWindow(viewport);
            this.activateViewport(gl, viewport);
            if (view.isSelected()) {
                this.viewRenderer.configureView(view);
            }
            await this.viewRenderer.drawView(gl, view);
            await view.drawTitle(gl);
        }
    }

    private async drawSelectedViewFullScreen(gl: WebGL2RenderingContext): Promise<void> {
        for (const viewport of this.viewportSet.getViewports()) {
            if (!viewport.isActive() || !this.viewportSet.isSelected(viewport)) {
                continue;
            }

            const view: WebGLViewportWindow = this.getWindow(viewport);
            this.activateViewport(gl, viewport);
            gl.viewport(0, 0, this.viewportSet.getSizeXInPixels(), this.viewportSet.getSizeYInPixels());
            this.viewRenderer.configureView(view);
            await this.viewRenderer.drawView(gl, view);
            await view.drawTitle(gl);
        }
    }

    private activateViewport(gl: WebGL2RenderingContext, viewport: Viewport): void {
        viewport.updatePixelArea(this.viewportSet.getSizeXInPixels(), this.viewportSet.getSizeYInPixels());
        gl.viewport(
            viewport.getPixelStartX(),
            viewport.getPixelStartY(),
            viewport.getPixelSizeX(),
            viewport.getPixelSizeY(),
        );
    }

    /**
    Draws the line bordering a viewport, in a highlight color if the viewport
    is the selected one (see `ViewportDecorationPainter.paintBorder`).
    PRE: the GL viewport is set to the full set area.
    */
    private async drawBorder(gl: WebGL2RenderingContext, viewport: Viewport): Promise<void> {
        const border = new Gizmo3DDrawList();

        ViewportDecorationPainter.paintBorder(border, this.viewportSet, viewport);
        if (border.getPrimitives().length === 0) {
            return;
        }
        gl.disable(gl.DEPTH_TEST);
        await WebGLGizmo3DDrawListRenderer.draw(gl, border, Matrix4x4d.identityMatrix());
        gl.enable(gl.DEPTH_TEST);
    }
}
