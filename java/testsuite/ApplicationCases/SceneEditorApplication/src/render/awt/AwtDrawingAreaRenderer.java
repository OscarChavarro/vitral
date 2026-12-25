package render.awt;

// AWT classes
import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.image.BufferedImage;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportSet;
import vsdk.toolkit.render.awt.AwtGizmo2DDrawListRenderer;
import vsdk.toolkit.render.awt.AwtRGBImageUncompressedRenderer;
import vsdk.toolkit.render.gizmo.CameraControlGizmo2DPainter;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import vsdk.toolkit.render.gizmo.RotateGizmo2DPainter;
import vsdk.toolkit.render.gizmo.ScaleGizmo2DPainter;
import vsdk.toolkit.render.gizmo.TranslateGizmo2DPainter;

// Application classes
import model.ApplicationModel;
import model.DrawingArea;
import model.Scene;
import model.selection.SceneSelectionEditor;
import render.DrawingAreaGizmoPresenter;
import render.DrawingAreaHost;
import render.FrameCaptureService;
import render.ProjectedLineLayer;
import render.ProjectedLinesViewBuilder;
import render.ProjectedPolygon;
import render.ProjectedSurfacesViewBuilder;

/**
Draws the scene in the viewports of a `DrawingArea` using only the 2D
operations of AWT, the counterpart of `Jogl4DrawingAreaRenderer` for a
drawing surface without any 3D API. As AWT knows nothing about cameras or
depth, every viewport is computed in the processor, in one of the render
modes AWT offers (see `model.RenderTechnology.AWT`):
  - Hidden lines: the scene is projected as lines by `ProjectedLinesViewBuilder`
    (wireframe, or hidden line removal for the solids when the rendering
    configuration asks for surfaces) and drawn by
    `AwtProjectedLineLayerRenderer`.
  - Raytracing: the raytraced image is drawn as is, and the editor
    annotations (selection corners, lights...) are drawn over it as lines,
    without depth test.
  - Hidden surfaces: the visible polygons of the solids, computed by
    `ProjectedSurfacesViewBuilder` (hidden surface removal by polygon area
    sorting of Weiler and Atherton, with the shadows of the solids if the
    viewport asks for them), are filled by `AwtProjectedPolygonRenderer`, and
    the annotations are drawn over them as over a raytraced image. When the
    rendering configuration turns the surfaces off and the lines on, only
    the contours of those polygons are drawn: with constant shading (no
    light) all of them with the line color of the configuration, otherwise
    each one with the color of its polygon.

Over the selected viewport the camera control gizmo (ViewCube) is drawn as
a HUD at its upper right corner, with the hidden lines of its parts removed
by Appel's algorithm (see `CameraControlGizmo2DPainter`).

Over both, the manipulation gizmo of the interaction mode and the input
gizmo (numeric boxes) of the selected viewport are drawn as 2D primitives
computed by the gizmo painters of `vsdk.toolkit.render.gizmo` (hidden
surfaces solved with the painter's algorithm) and drawn by
`AwtGizmo2DDrawListRenderer`.

The frame is composed in an off-screen image with one pixel for each
physical pixel of the screen (the "surface" of `DrawingArea`), which is also
the frame buffer read by `FrameCaptureService`.

Not presented yet in this technology: the visual debug ray, the depth buffer captures and the projected views debugger.
*/
public class AwtDrawingAreaRenderer
{
    private static final Color SET_BACKGROUND = new Color(0.77f, 0.77f, 0.77f);

    private final ApplicationModel model;
    private final Scene theScene;
    private final DrawingArea drawingArea;
    private final ViewportSet viewportSet;
    private final DrawingAreaHost host;
    private final FrameCaptureService frameCapture;
    private final ProjectedLinesViewBuilder linesBuilder;
    private final ProjectedSurfacesViewBuilder surfacesBuilder;
    private final AwtViewportSetRenderer viewportSetRenderer;
    private final DrawingAreaGizmoPresenter gizmoPresenter;
    private final Gizmo2DDrawList gizmoDrawList;
    private final Gizmo2DDrawList cameraControlDrawList;
    private final CameraControlGizmo2DPainter cameraControlPainter;
    private BufferedImage frame;

    /**
    @param model application model
    @param host services from the GUI technology hosting the surface
    @param selectedViewportListener notified with the viewport about to be
    drawn when it is the selected one (or the only one shown), so interaction
    techniques can work over its camera
    @param translationGizmo gizmo to draw in translation mode
    @param rotateGizmo gizmo to draw in rotation mode
    @param scaleGizmo gizmo to draw in scale mode
    */
    public AwtDrawingAreaRenderer(ApplicationModel model, DrawingAreaHost host,
                                  Consumer<Viewport> selectedViewportListener,
                                  TranslateGizmo translationGizmo,
                                  RotateGizmo rotateGizmo,
                                  ScaleGizmo scaleGizmo)
    {
        this.model = model;
        this.theScene = model.getScene();
        this.drawingArea = model.getDrawingArea();
        this.viewportSet = drawingArea.getViewportSet();
        this.host = host;
        this.frameCapture = new FrameCaptureService(model, host);
        this.linesBuilder = new ProjectedLinesViewBuilder();
        this.surfacesBuilder = new ProjectedSurfacesViewBuilder();
        this.frame = null;
        this.gizmoPresenter = new DrawingAreaGizmoPresenter(drawingArea,
            new SceneSelectionEditor(theScene), translationGizmo, rotateGizmo, scaleGizmo);
        this.gizmoDrawList = new Gizmo2DDrawList();
        this.cameraControlDrawList = new Gizmo2DDrawList();
        this.cameraControlPainter = new CameraControlGizmo2DPainter();

        viewportSetRenderer = new AwtViewportSetRenderer(viewportSet,
            new AwtViewportSetRenderer.ViewRenderer() {
                @Override
                public void configureView(Viewport viewport) {
                    selectedViewportListener.accept(viewport);
                }

                @Override
                public void drawView(Graphics2D g, Viewport viewport, int x,
                                     int y, int width, int height) {
                    AwtDrawingAreaRenderer.this.drawView(g, viewport, x, y,
                        width, height);
                }
            });
    }

    /**
    Draws a frame.
    @param target graphics of the component presenting the drawing area
    @param canvasWidth width of the component, in logical pixels
    @param canvasHeight height of the component, in logical pixels
    @param pixelScale physical pixels for each logical pixel (i.e. 2 on high
    density displays)
    */
    public void display(Graphics2D target, int canvasWidth, int canvasHeight,
                        double pixelScale)
    {
        if ( canvasWidth <= 0 || canvasHeight <= 0 ) {
            return;
        }
        host.beforeFrame();
        reportUnsupportedRequests();
        drawingArea.updateSurfaceSize(
            (int)Math.round(canvasWidth * pixelScale),
            (int)Math.round(canvasHeight * pixelScale));
        viewportSet.enforceAvailableRenderModes();

        int width = viewportSet.getSizeXInPixels();
        int height = viewportSet.getSizeYInPixels();
        if ( frame == null || frame.getWidth() != width || frame.getHeight() != height ) {
            frame = new BufferedImage(width, height, BufferedImage.TYPE_INT_RGB);
        }

        Graphics2D g = frame.createGraphics();
        try {
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING,
                RenderingHints.VALUE_ANTIALIAS_ON);
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING,
                RenderingHints.VALUE_TEXT_ANTIALIAS_ON);
            g.setRenderingHint(RenderingHints.KEY_STROKE_CONTROL,
                RenderingHints.VALUE_STROKE_PURE);
            g.setColor(SET_BACKGROUND);
            g.fillRect(0, 0, width, height);
            viewportSetRenderer.draw(g, host.isFullScreenGuiMode());
        }
        finally {
            g.dispose();
        }

        if ( frameCapture.isFrameExportPending() ) {
            frameCapture.exportPendingFrame(
                new AwtFrameBufferSource(frame, 0, 0, width, height));
        }

        target.drawImage(frame, 0, 0, canvasWidth, canvasHeight, null);
    }

    private void drawView(Graphics2D g, Viewport viewport, int x, int y,
                          int width, int height)
    {
        List<ProjectedLineLayer> layers;
        boolean raytraced = viewport.getRenderMode() == Viewport.RENDER_MODE_RAYTRACING;
        boolean hiddenSurfaces =
            viewport.getRenderMode() == Viewport.RENDER_MODE_HIDDEN_SURFACES;

        theScene.setActiveCamera(viewport.getActiveCamera());
        theScene.setQualityTemplate(viewport.getRendererConfiguration());

        if ( raytraced ) {
            theScene.activateSelectedBackground();
            model.setRaytracedImageWidth(width);
            model.setRaytracedImageHeight(height);
            host.raytraceImage();
            AwtRGBImageUncompressedRenderer.draw(g, model.getRaytracedImage(), x, y);
        }
        else {
            g.setColor(AwtProjectedLineLayerRenderer.toAwtColor(
                theScene.getSimpleBackground().colorInDireccion(
                    theScene.getActiveCamera().getFront())));
            g.fillRect(x, y, width, height);
        }

        if ( hiddenSurfaces ) {
            drawHiddenSurfaces(g, viewport, x, y, width, height);
        }

        try {
            layers = linesBuilder.buildView(theScene, viewport,
                host.getBodyEditFeedbackProvider(),
                !raytraced && !hiddenSurfaces);
        }
        catch ( RuntimeException e ) {
            // A failure of the line algorithms over some body must not break
            // the presentation of the whole set
            Logger.reportMessage(this, VSDK.WARNING, "drawView",
                "Can not compute the lines of viewport \"" +
                viewportSet.getTitleFor(viewport) + "\": " + e);
            layers = new ArrayList<ProjectedLineLayer>();
        }
        AwtProjectedLineLayerRenderer.draw(g, layers, x, y, width, height,
            viewportSet.getElementScaler().getScale());

        // Must be the last to draw, over the scene
        drawGizmos(g, viewport, x, y, width, height);

        frameCapture.copyColorBufferIfNeeded(
            new AwtFrameBufferSource(frame, x, y, width, height),
            viewportSet.isSelected(viewport));
    }

    private void drawHiddenSurfaces(Graphics2D g, Viewport viewport, int x,
                                    int y, int width, int height)
    {
        List<ProjectedPolygon> polygons;

        try {
            polygons = surfacesBuilder.buildView(theScene, viewport, width,
                height, drawingArea.getContentGeneration(),
                viewport.getRendererConfiguration().isWithShadowsSet());
        }
        catch ( RuntimeException e ) {
            // As with the lines, a failure over some body must not break the
            // presentation of the whole set
            Logger.reportMessage(this, VSDK.WARNING, "drawHiddenSurfaces",
                "Can not compute the visible surfaces of viewport \"" +
                viewportSet.getTitleFor(viewport) + "\": " + e);
            return;
        }

        RendererConfiguration quality = viewport.getRendererConfiguration();
        if ( !quality.isSurfacesSet() && quality.isWiresSet() ) {
            ColorRgb lineColor = null;
            if ( quality.getShadingType() == RendererConfiguration.SHADING_TYPE_NOLIGHT ) {
                lineColor = quality.getWireColor();
            }
            AwtProjectedPolygonRenderer.drawContours(g, polygons, x, y, width,
                height, (float)Math.max(1.0, viewportSet.getElementScaler().getScale()),
                lineColor);
        }
        else {
            AwtProjectedPolygonRenderer.draw(g, polygons, x, y, width, height);
        }
    }

    private void drawGizmos(Graphics2D g, Viewport viewport, int x, int y,
                            int width, int height)
    {
        Camera camera = theScene.getActiveCamera();

        gizmoDrawList.clear();
        switch ( gizmoPresenter.prepareForView(camera) ) {
          case TRANSLATE:
            TranslateGizmo2DPainter.paint(gizmoDrawList,
                gizmoPresenter.getTranslationGizmo(), camera,
                viewportSet.getElementScaler());
            break;
          case ROTATE:
            RotateGizmo2DPainter.paint(gizmoDrawList,
                gizmoPresenter.getRotateGizmo(), camera,
                viewportSet.getElementScaler());
            break;
          case SCALE:
            ScaleGizmo2DPainter.paint(gizmoDrawList,
                gizmoPresenter.getScaleGizmo(), camera);
            break;
          default:
            break;
        }

        // Only the selected viewport shows them: it is the one that receives the keyboard
        InputGizmo inputGizmo = gizmoPresenter.getInputGizmo();
        if ( inputGizmo == null && model.getRayGizmo().isVisible() ) {
            inputGizmo = model.getRayGizmo().getInputGizmo();
        }
        if ( inputGizmo != null && viewportSet.isSelected(viewport) ) {
            InputGizmo2DPainter.paint(gizmoDrawList, inputGizmo, width, height,
                viewportSet.getElementScaler(),
                AwtGizmo2DDrawListRenderer.TEXT_MEASURER);
        }
        AwtGizmo2DDrawListRenderer.draw(g, gizmoDrawList, x, y);

        // The HUD of the selected viewport is over everything
        if ( viewportSet.isSelected(viewport) ) {
            CameraControlGizmo cameraControl = model.getCameraControlGizmo();

            cameraControlDrawList.clear();
            cameraControl.placeInViewport(viewport, viewportSet.getElementScaler());
            cameraControlPainter.paint(cameraControlDrawList, cameraControl,
                viewportSet.getElementScaler());
            AwtGizmo2DDrawListRenderer.draw(g, cameraControlDrawList, x, y);
        }
    }

    /**
    Captures that need a depth buffer or a 3D API are not available in AWT:
    they are reported and dropped, instead of being left pending.
    */
    private void reportUnsupportedRequests()
    {
        if ( drawingArea.isDepthCaptureRequested() ) {
            drawingArea.setDepthCaptureRequested(false);
            drawingArea.setContoursRequested(false);
            host.showStatusMessage("Depth buffer captures are not available when rendering with AWT");
        }
        if ( drawingArea.isProjectedViewsDebugRequested() ) {
            drawingArea.setProjectedViewsDebugRequested(false);
            host.showStatusMessage("Projected views debugging is not available when rendering with AWT");
        }
    }
}
