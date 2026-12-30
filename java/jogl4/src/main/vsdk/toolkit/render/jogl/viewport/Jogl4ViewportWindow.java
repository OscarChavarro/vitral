//=   previous "JoglView" class at SceneEditorApplication example).         =

package vsdk.toolkit.render.jogl.viewport;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.render.jogl.gizmo.Jogl4CameraControlGizmoRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo3DDrawListRenderer;
import vsdk.toolkit.render.gizmo.CameraControlGizmo2DPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.gizmo.ReferenceFrameGizmo2DPainter;
import vsdk.toolkit.render.gizmo.RotateGizmo2DPainter;
import vsdk.toolkit.render.gizmo.TranslateGizmo2DPainter;
import vsdk.toolkit.render.viewport.ViewportDecorationPainter;

// Framework classes
import vsdk.toolkit.gui.viewport.ViewportElementScaler;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportSet;

/**
JOGL presentation of one `Viewport` of a `ViewportSet`: grid, reference base,
title and gizmo labels. It holds the JOGL/image resources needed for that
drawing, and reads everything else (cameras, areas, selection) from the
injected model. It does not depend on AWT/Swing: user interaction is processed
in the `application.gui` package, and label images are provided by the
injected `LabelImageProvider`.
*/
public class Jogl4ViewportWindow
{
    private final ViewportSet viewportSet;
    private final Viewport viewport;
    private final ReferenceFrameGizmo referenceFrameGizmo = new ReferenceFrameGizmo();
    // Presentations of the 2D primitives (labels, input gizmo) drawn over
    // this viewport, one for each list drawn in a frame, as each one keeps
    // the label images of its list
    private final Jogl4Gizmo2DDrawListRenderer titleOverlay;
    private final Jogl4Gizmo2DDrawListRenderer referenceFrameOverlay;
    private final Jogl4Gizmo2DDrawListRenderer translateGizmoOverlay;
    private final Jogl4Gizmo2DDrawListRenderer rotateGizmoOverlay;
    private final Jogl4Gizmo2DDrawListRenderer inputGizmoOverlay;
    private final Jogl4Gizmo2DDrawListRenderer cameraControlGizmoOverlay;

    // Each Jogl4ViewportWindow can call a different visualization algorithm
    public static final int RENDER_MODE_ZBUFFER = Viewport.RENDER_MODE_Z_BUFFER;
    public static final int RENDER_MODE_RAYTRACING = Viewport.RENDER_MODE_RAYTRACING;

    public Jogl4ViewportWindow(ViewportSet viewportSet,
                               Viewport viewport,
                               LabelImageProvider labelImageProvider)
    {
        this.viewportSet = viewportSet;
        this.viewport = viewport;
        this.titleOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.referenceFrameOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.translateGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.rotateGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.inputGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.cameraControlGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
    }

    public Viewport getViewport()
    {
        return viewport;
    }

    public int getRenderMode()
    {
        return viewport.getRenderMode();
    }

    public int getViewportStartX()
    {
        return viewport.getPixelStartX();
    }

    public int getViewportStartY()
    {
        return viewport.getPixelStartY();
    }

    public int getViewportSizeX()
    {
        return viewport.getPixelSizeX();
    }

    public int getViewportSizeY()
    {
        return viewport.getPixelSizeY();
    }

    public boolean isSelected()
    {
        return viewportSet.isSelected(viewport);
    }

    public boolean isActive()
    {
        return viewport.isActive();
    }

    public Camera getCamera()
    {
        return viewport.getActiveCamera();
    }

    public RendererConfiguration getRendererConfiguration()
    {
        return viewport.getRendererConfiguration();
    }

    /**
    Draws the reference frame gizmo at the lower left corner of the viewport.
    Its size, line width and labels follow the screen resolution (see
    `ViewportElementScaler`), so it keeps a similar apparent size.
    */
    public void drawReferenceBase(GL4 gl)
    {
        ViewportElementScaler elementScaler = viewportSet.getElementScaler();

        referenceFrameGizmo.applyScale(elementScaler);

        Matrix4x4d cameraRotation = viewport.getActiveCamera().getRotation();
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        Jogl4Gizmo3DDrawListRenderer.drawReferenceFrameGizmo(gl,
            referenceFrameGizmo, cameraRotation,
            viewport.getPixelStartX(), viewport.getPixelStartY());
        ReferenceFrameGizmo2DPainter.paintLabels(labels, referenceFrameGizmo,
            cameraRotation, viewport.getPixelSizeY(), elementScaler);
        drawOverlay(gl, referenceFrameOverlay, labels);
    }

    /**
    Draws 2D primitives (in pixels from the upper left corner of this
    viewport) over this viewport.
    */
    private void drawOverlay(GL4 gl, Jogl4Gizmo2DDrawListRenderer overlay,
                             Gizmo2DDrawList list)
    {
        overlay.draw(gl, list, viewport.getPixelStartX(),
            viewport.getPixelStartY(), viewport.getPixelSizeX(),
            viewport.getPixelSizeY(), viewportSet.getSizeXInPixels(),
            viewportSet.getSizeYInPixels());
    }

    private void drawGridRectangle(GL4 gl)
    {
        Gizmo3DDrawList grid = new Gizmo3DDrawList();

        ViewportDecorationPainter.paintGrid(grid, viewport.getActiveCamera());
        gl.glEnable(GL4.GL_DEPTH_TEST);
        Jogl4Gizmo3DDrawListRenderer.draw(gl, grid,
            viewport.getActiveCamera().calculateProjectionMatrix());
    }

    public void toggleGrid()
    {
        viewport.toggleGrid();
    }

    public void drawGrid(GL4 gl)
    {
        //- Draw reference grid plane -------------------------------------
        if ( viewport.isShowGrid() ) drawGridRectangle(gl);
    }

    /**
    Deletes the OpenGL resources (label textures) of this window.
    PRE: the OpenGL context that created them is current, i.e. when it is
    about to be destroyed.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        titleOverlay.disposeGlResources(gl);
        referenceFrameOverlay.disposeGlResources(gl);
        translateGizmoOverlay.disposeGlResources(gl);
        rotateGizmoOverlay.disposeGlResources(gl);
        inputGizmoOverlay.disposeGlResources(gl);
        cameraControlGizmoOverlay.disposeGlResources(gl);
    }

    /**
    Forgets the label textures, because the context that owned them is
    gone; they are created again when needed.
    */
    public void invalidateGlResources()
    {
        titleOverlay.invalidateGlResources();
        referenceFrameOverlay.invalidateGlResources();
        translateGizmoOverlay.invalidateGlResources();
        rotateGizmoOverlay.invalidateGlResources();
        inputGizmoOverlay.invalidateGlResources();
        cameraControlGizmoOverlay.invalidateGlResources();
    }

    /**
    Draws the title of the viewport at its upper left corner (see
    `ViewportDecorationPainter.paintTitle`).
    @param gl OpenGL context
    */
    public void drawTitle(GL4 gl)
    {
        Gizmo2DDrawList title = new Gizmo2DDrawList();

        ViewportDecorationPainter.paintTitle(title, viewportSet, viewport,
            titleOverlay.getLabelImageCache());
        drawOverlay(gl, titleOverlay, title);
    }

    /**
    Draws a camera control gizmo (ViewCube) as a HUD over this viewport, with
    the labels of its faces. The gizmo must be already placed in this
    viewport (see `CameraControlGizmo.placeInViewport`).
    @param gl OpenGL context
    @param gizmo the gizmo
    */
    public void drawCameraControlGizmo(GL4 gl, CameraControlGizmo gizmo)
    {
        ViewportElementScaler elementScaler = viewportSet.getElementScaler();
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        Jogl4CameraControlGizmoRenderer.draw(gl, gizmo,
            viewport.getPixelStartX(), viewport.getPixelStartY(),
            viewport.getPixelSizeY(), (float)elementScaler.scaleLength(1.0));
        CameraControlGizmo2DPainter.paintLabels(labels, gizmo, elementScaler);
        drawOverlay(gl, cameraControlGizmoOverlay, labels);
    }

    /**
    Draws the labels of the axes of a translate gizmo next to their tips
    (see `TranslateGizmo2DPainter.paintLabels`).
    @param gl OpenGL context
    @param gizmo the gizmo
    */
    public void drawLabelsForTranslateGizmo(GL4 gl, TranslateGizmo gizmo)
    {
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        TranslateGizmo2DPainter.paintLabels(labels, gizmo,
            viewport.getActiveCamera(), viewportSet.getElementScaler());
        drawOverlay(gl, translateGizmoOverlay, labels);
    }

    /**
    Draws the label with the angle, in degrees, of the rotation arc of a
    rotate gizmo (if it is showing one), next to the middle of the arc and
    with its color (see `RotateGizmo2DPainter.paintArcLabel`).
    @param gl OpenGL context
    @param gizmo the gizmo
    */
    public void drawLabelForRotateGizmoArc(GL4 gl, RotateGizmo gizmo)
    {
        Gizmo2DDrawList labels = new Gizmo2DDrawList();

        RotateGizmo2DPainter.paintArcLabel(labels, gizmo,
            viewport.getActiveCamera(), viewportSet.getElementScaler());
        drawOverlay(gl, rotateGizmoOverlay, labels);
    }

    /**
    Draws an input gizmo (numeric boxes the user can edit) at the lower right
    corner of the viewport (see `InputGizmo2DPainter`).
    @param gl OpenGL context
    @param gizmo the gizmo
    */
    public void drawInputGizmo(GL4 gl, InputGizmo gizmo)
    {
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        InputGizmo2DPainter.paint(list, gizmo, viewport.getPixelSizeX(),
            viewport.getPixelSizeY(), viewportSet.getElementScaler(),
            inputGizmoOverlay.getLabelImageCache());
        drawOverlay(gl, inputGizmoOverlay, list);
    }
}
