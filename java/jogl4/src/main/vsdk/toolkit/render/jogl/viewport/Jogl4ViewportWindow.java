//=   previous "JoglView" class at SceneEditorApplication example).         =

package vsdk.toolkit.render.jogl.viewport;

// Java basic classes
import java.util.ArrayList;
import java.util.List;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.RGBAImageUncompressed;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4CameraControlGizmoRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo3DDrawListRenderer;
import vsdk.toolkit.render.gizmo.CameraControlGizmo2DPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.gizmo.ReferenceFrameGizmo2DPainter;
import vsdk.toolkit.render.gizmo.RotateGizmo2DPainter;
import vsdk.toolkit.render.gizmo.TranslateGizmo2DPainter;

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
    // Sizes, in pixels, designed for legacy resolutions; they are enlarged
    // for bigger screens by the element scaler of the viewport set
    private static final int BASE_TITLE_FONT_SIZE = 14;
    private static final int BASE_TITLE_BORDER_X = 4;
    private static final int BASE_TITLE_BORDER_Y = 1;

    private final ViewportSet viewportSet;
    private final Viewport viewport;
    private final LabelImageProvider labelImageProvider;

    private String title;
    private ColorRgb titleColor;
    private int titleFontSize;
    private RGBAImageUncompressed titleImage;
    // Label images no longer used, whose textures must be released
    private final List<RGBAImageUncompressed> discardedLabelImages =
        new ArrayList<RGBAImageUncompressed>();
    private final ReferenceFrameGizmo referenceFrameGizmo = new ReferenceFrameGizmo();
    // Presentations of the 2D primitives (labels, input gizmo) drawn over
    // this viewport, one for each list drawn in a frame, as each one keeps
    // the label images of its list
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
        this.labelImageProvider = labelImageProvider;
        this.referenceFrameOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.translateGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.rotateGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.inputGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);
        this.cameraControlGizmoOverlay = new Jogl4Gizmo2DDrawListRenderer(labelImageProvider);

        updateTitleImage();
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
        Matrix4x4d R;
        double yaw, pitch;
        Matrix4x4d gridTransform = new Matrix4x4d();

        R = viewport.getActiveCamera().getRotation();
        yaw = Math.toDegrees(R.obtainEulerYawAngle());
        pitch = Math.toDegrees(R.obtainEulerPitchAngle());

        if ( viewport.getActiveCamera().getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL &&
              (pitch > -45 && pitch < 45) ) {
            if ( (yaw > 45 && yaw < 135) ||
                 (yaw < -45 && yaw > -135) ) {
                gridTransform = new Matrix4x4d().axisRotation(Math.toRadians(90), 1, 0, 0);
            }
            else {
                gridTransform = new Matrix4x4d().axisRotation(Math.toRadians(90), 0, 1, 0);
            }
        }

        //-----------------------------------------------------------------
        int nx = 14; // Must be an even number
        int ny = 14; // Must be an even number
        double dx = 1.0;
        double dy = 1.0;
        int x, y;
        double minx = -(((double)nx)/2) * dx;
        double maxx = (((double)nx)/2) * dx;
        double miny = -(((double)ny)/2) * dy;
        double maxy = (((double)ny)/2) * dy;

        ArrayList<Float> p = new ArrayList<Float>();
        ArrayList<Float> c = new ArrayList<Float>();

        for ( x = 0; x <= nx; x++ ) {
            if ( x == nx/2 ) continue;
            addGridLine(p, c, minx + ((double)x)*dx, miny, minx + ((double)x)*dx, maxy, 0.37f);
        }
        for ( y = 0; y <= ny; y++ ) {
            if ( y == ny/2 ) continue;
            addGridLine(p, c, minx, minx + ((double)y)*dy, maxx, minx + ((double)y)*dy, 0.37f);
        }
        addGridLine(p, c, minx + ((double)(nx/2))*dx, miny, minx + ((double)(nx/2))*dx, maxy, 0.0f);
        addGridLine(p, c, minx, minx + ((double)(ny/2))*dy, maxx, minx + ((double)(ny/2))*dy, 0.0f);

        float[] positions = new float[p.size()];
        float[] colors = new float[c.size()];
        for ( int i = 0; i < positions.length; i++ ) {
            positions[i] = p.get(i);
            colors[i] = c.get(i);
        }

        gl.glEnable(GL4.GL_DEPTH_TEST);
        Jogl4LineRenderer.drawLines(gl,
            viewport.getActiveCamera().calculateProjectionMatrix().multiply(gridTransform),
            positions, colors, 1.0f);
    }

    private static void addGridLine(ArrayList<Float> p, ArrayList<Float> c,
        double x0, double y0, double x1, double y1, float gray)
    {
        p.add((float)x0); p.add((float)y0); p.add(0.0f);
        p.add((float)x1); p.add((float)y1); p.add(0.0f);
        for ( int i = 0; i < 2; i++ ) {
            c.add(gray); c.add(gray); c.add(gray);
        }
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
    Draws a label image with its upper left corner at a position of the
    viewport, measured in pixels from its upper left corner.
    */
    public void drawTextureString2D(GL4 gl, int x, int y, RGBAImageUncompressed i)
    {
        drawLabelImage(gl, i,
            viewport.getPixelStartX() + x,
            viewport.getPixelStartY() + (viewport.getPixelSizeY() - y));
    }

    /**
    Draws a label image with its lower left corner at a position of the
    surface, in window coordinates.

    The image is uploaded to a texture the first time it is used and drawn as a
    textured quad in window coordinates, over the whole surface of the
    viewport set, with an explicitly configured state (alpha blending, no
    depth test). Both the color and the transparency of the label come only
    from the image. The GL viewport does not clip 2D quads drawn over the whole
    surface, so the label is clipped to the area of this viewport with the
    scissor test, and the parts that fall outside are not drawn over its
    neighbors. The state changed is restored.

    @param gl OpenGL context
    @param image label image
    @param windowX horizontal position of the lower left corner
    @param windowY vertical position of the lower left corner, from the bottom
    */
    private void drawLabelImage(GL4 gl, RGBAImageUncompressed image, double windowX, double windowY)
    {
        int[] currentViewport = new int[4];

        gl.glGetIntegerv(GL4.GL_VIEWPORT, currentViewport, 0);

        int surfaceWidth = viewportSet.getSizeXInPixels();
        int surfaceHeight = viewportSet.getSizeYInPixels();
        if ( surfaceWidth <= 0 || surfaceHeight <= 0 ) {
            surfaceWidth = currentViewport[0] + currentViewport[2];
            surfaceHeight = currentViewport[1] + currentViewport[3];
        }

        releaseDiscardedLabelTextures(gl);
        int texture = Jogl4ImageRenderer.activate(gl, image);
        double x0 = Math.round(windowX);
        double y0 = Math.round(windowY);
        double x1 = x0 + image.getXSize();
        double y1 = y0 + image.getYSize();

        // Window coordinates to clip space
        Matrix4x4d toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / surfaceWidth).withVal(0, 3, -1.0)
            .withVal(1, 1, 2.0 / surfaceHeight).withVal(1, 3, -1.0);
        float[] positions = new float[] {
            (float)x0, (float)y0, 0,
            (float)x1, (float)y0, 0,
            (float)x1, (float)y1, 0,
            (float)x0, (float)y0, 0,
            (float)x1, (float)y1, 0,
            (float)x0, (float)y1, 0
        };
        float[] uvs = new float[] {
            0, 0,  1, 0,  1, 1,
            0, 0,  1, 1,  0, 1
        };

        boolean scissorWasEnabled = gl.glIsEnabled(GL4.GL_SCISSOR_TEST);
        int[] previousScissor = new int[4];

        gl.glGetIntegerv(GL4.GL_SCISSOR_BOX, previousScissor, 0);

        gl.glViewport(0, 0, surfaceWidth, surfaceHeight);
        gl.glEnable(GL4.GL_SCISSOR_TEST);
        gl.glScissor(viewport.getPixelStartX(), viewport.getPixelStartY(),
            viewport.getPixelSizeX(), viewport.getPixelSizeY());
        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glEnable(GL4.GL_BLEND);
        gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);

        Jogl4ImageRenderer.drawTexturedQuad(gl, texture, toClip, positions, uvs, 1.0f, 1.0f, 1.0f);

        gl.glDisable(GL4.GL_BLEND);
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glScissor(previousScissor[0], previousScissor[1], previousScissor[2], previousScissor[3]);
        if ( !scissorWasEnabled ) {
            gl.glDisable(GL4.GL_SCISSOR_TEST);
        }
        gl.glViewport(currentViewport[0], currentViewport[1], currentViewport[2], currentViewport[3]);
    }

    /**
    Releases the textures of the label images that are no longer used.
    */
    private void releaseDiscardedLabelTextures(GL4 gl)
    {
        for ( RGBAImageUncompressed discarded : discardedLabelImages ) {
            Jogl4ImageRenderer.unload(gl, discarded);
        }
        discardedLabelImages.clear();
    }

    /**
    Deletes the OpenGL resources (label textures) of this window.
    PRE: the OpenGL context that created them is current, i.e. when it is
    about to be destroyed.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        releaseDiscardedLabelTextures(gl);
        referenceFrameOverlay.disposeGlResources(gl);
        translateGizmoOverlay.disposeGlResources(gl);
        rotateGizmoOverlay.disposeGlResources(gl);
        inputGizmoOverlay.disposeGlResources(gl);
        if ( titleImage != null ) {
            Jogl4ImageRenderer.unload(gl, titleImage);
        }
        cameraControlGizmoOverlay.disposeGlResources(gl);
    }

    /**
    Forgets the pending release of label textures, because the context that
    owned them is gone. The label images themselves are kept, and their
    textures are created again when needed.
    */
    public void invalidateGlResources()
    {
        discardedLabelImages.clear();
        referenceFrameOverlay.invalidateGlResources();
        translateGizmoOverlay.invalidateGlResources();
        rotateGizmoOverlay.invalidateGlResources();
        inputGizmoOverlay.invalidateGlResources();
        cameraControlGizmoOverlay.invalidateGlResources();
    }

    public void drawTitle(GL4 gl)
    {
        updateTitleImage();

        ViewportElementScaler elementScaler = viewportSet.getElementScaler();
        int borderx = elementScaler.scaleSize(BASE_TITLE_BORDER_X);
        int bordery = elementScaler.scaleSize(BASE_TITLE_BORDER_Y);

        // The area of the title (its border included, so it can be easily
        // pointed) is informed to the model, for interaction
        viewport.setTitleArea(0, 0,
            titleImage.getXSize() + 2*borderx, titleImage.getYSize() + 2*bordery);

        drawTextureString2D(gl, borderx, titleImage.getYSize() + bordery, titleImage);
    }

    /**
    The title is given by the viewport set (it follows the active camera and
    the language selected by the user), its color is configured in the viewport
    set (it depends on whether the viewport is selected) and its size depends
    on the screen resolution (see `ViewportElementScaler`), so the image is
    regenerated whenever any of them changes.
    */
    private void updateTitleImage()
    {
        String currentTitle = viewportSet.getTitleFor(viewport);
        ColorRgb currentColor = viewportSet.getTitleColorFor(viewport);
        int currentFontSize = viewportSet.getElementScaler().scaleSize(BASE_TITLE_FONT_SIZE);

        if ( titleImage == null || !currentTitle.equals(title) ||
             !currentColor.equals(titleColor) ||
             currentFontSize != titleFontSize ) {
            title = currentTitle;
            titleColor = currentColor;
            titleFontSize = currentFontSize;
            if ( titleImage != null ) {
                discardedLabelImages.add(titleImage);
            }
            titleImage = labelImageProvider.createLabelImage(title, titleColor, titleFontSize);
        }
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
