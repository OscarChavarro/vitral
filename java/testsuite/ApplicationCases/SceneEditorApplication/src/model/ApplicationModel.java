package model;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.function.Function;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.gui.viewport.ViewportSet;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.element.Intersection;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.gui.gizmo.RayGizmo;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.ZBuffer;

import model.history.EditHistory;

public class ApplicationModel
{
    private Scene scene;
    private RGBImageUncompressed raytracedImage;
    /// OpenGL depth of `raytracedImage` when it is shown in a viewport
    private ZBuffer raytracedDepth;
    private RGBImageUncompressed zbufferImage;
    private int raytracedImageWidth;
    private int raytracedImageHeight;
    private RGBColorPalette palette;
    private RayGizmo rayGizmo;
    /// ViewCube shown over the selected viewport, controlling its camera
    private final CameraControlGizmo cameraControlGizmo = new CameraControlGizmo();
    private final List<ViewportSet> viewportSets;
    private int activeViewportSetIndex;
    private Widget i18nContext;
    private final SceneLightFactory lightFactory = new SceneLightFactory();
    private final DrawingArea drawingArea;
    private final GuiState guiState = new GuiState();
    private final EditHistory editHistory = new EditHistory(this::getScene);

    /**
    Creates the model with one standard `ViewportSet`. More sets can be added
    to support users working with several displays.
    */
    public ApplicationModel()
    {
        viewportSets = new ArrayList<ViewportSet>();
        viewportSets.add(ViewportSet.createStandardSet("Display 1"));
        activeViewportSetIndex = 0;
        drawingArea = new DrawingArea(viewportSets.get(0));
    }

    /**
    @return state of the GUI that does not depend on the GUI technology
    */
    public GuiState getGuiState()
    {
        return guiState;
    }

    /**
    @return the drawing area presenting the viewport set of the first display
    */
    public DrawingArea getDrawingArea()
    {
        return drawingArea;
    }

    /**
    @return a read-only view of the viewport sets, one for each display
    */
    public List<ViewportSet> getViewportSets()
    {
        return Collections.unmodifiableList(viewportSets);
    }

    public void addViewportSet(ViewportSet viewportSet)
    {
        if ( viewportSet != null ) {
            viewportSet.setI18nContext(i18nContext);
            viewportSets.add(viewportSet);
        }
    }

    /**
    @return the I18N context (GUI definition in the current language) shared by
    the viewport sets, or null if there is none yet
    */
    public Widget getI18nContext()
    {
        return i18nContext;
    }

    /**
    Sets the I18N context and propagates it to every viewport set, so they are
    presented with the messages of the language currently selected by the
    user. It must be called each time the GUI definition is loaded.
    @param i18nContext
    */
    public void setI18nContext(Widget i18nContext)
    {
        this.i18nContext = i18nContext;
        for ( ViewportSet viewportSet : viewportSets ) {
            viewportSet.setI18nContext(i18nContext);
        }
    }

    public int getActiveViewportSetIndex()
    {
        return activeViewportSetIndex;
    }

    public void setActiveViewportSetIndex(int activeViewportSetIndex)
    {
        if ( activeViewportSetIndex >= 0 && activeViewportSetIndex < viewportSets.size() ) {
            this.activeViewportSetIndex = activeViewportSetIndex;
        }
    }

    /**
    @return the viewport set of the display currently receiving interaction
    */
    public ViewportSet getActiveViewportSet()
    {
        return viewportSets.get(activeViewportSetIndex);
    }

    public Scene getScene()
    {
        return scene;
    }

    /**
    Replaces the edited scene. The operations of the scene history belong to
    the former scene, so they are forgotten.
    @param scene the new scene
    */
    public void setScene(Scene scene)
    {
        this.scene = scene;
        this.rayGizmo = new RayGizmo(makeRayGizmoIntersectionCallback(), 2);
        editHistory.getSceneHistory().clear();
    }

    /**
    Copies the camera imported with a complete scene into each viewport's
    perspective camera.  Orthographic view definitions (Top, Bottom, Left
    and Front) and the active view of every viewport are deliberately kept.
    The copy is resized to the actual viewport so the GPU projection uses the
    same aspect ratio as the CPU raytracer.
    */
    public void useImportedSceneCameraInViewports()
    {
        Camera importedCamera = scene.getActiveCamera();
        for ( ViewportSet viewportSet : viewportSets ) {
            for ( Viewport viewport : viewportSet.getViewports() ) {
                Camera perspectiveCamera = viewport.getPerspectiveCamera();
                perspectiveCamera.clone(importedCamera);
                perspectiveCamera.setName("Perspective");

                int width = viewport.getPixelSizeX();
                int height = viewport.getPixelSizeY();
                if ( width > 0 && height > 0 ) {
                    perspectiveCamera.updateViewportResize(width, height);
                }
            }
        }
    }

    /**
    @return undo/redo history of the scene and of the views of the viewports
    */
    public EditHistory getEditHistory()
    {
        return editHistory;
    }

    public Camera getCamera()
    {
        return scene.getCamera();
    }

    public Camera getActiveCamera()
    {
        return scene.getActiveCamera();
    }

    public void setActiveCamera(Camera activeCamera)
    {
        scene.setActiveCamera(activeCamera);
    }

    public List<Light> getLights()
    {
        return scene.getScene().getLights();
    }

    /**
    Adds a new point light to the scene, placed inside the view volume of a
    camera of the active viewport set (see `SceneLightFactory`).
    @return the added light, or null if no viewport is visible
    */
    public PointLight addNewLight()
    {
        PointLight light = lightFactory.createLight(getLights(), getActiveViewportSet());

        if ( light != null ) {
            getLights().add(light);
        }
        return light;
    }

    public List<SimpleBody> getSimpleBodies()
    {
        return scene.getScene().getSimpleBodies();
    }

    /**
    @return window space (OpenGL) depth of each pixel of the raytraced image
    of a viewport in CPU render mode, or null if there is none
    */
    public ZBuffer getRaytracedDepth()
    {
        return raytracedDepth;
    }

    /**
    @param raytracedDepth window space (OpenGL) depth of each pixel of the
    raytraced image, or null
    */
    public void setRaytracedDepth(ZBuffer raytracedDepth)
    {
        this.raytracedDepth = raytracedDepth;
    }

    public RGBImageUncompressed getRaytracedImage()
    {
        return raytracedImage;
    }

    /**
    Raytraces the full image (Rendering menu, automation services) in
    `getRaytracedImage` as the selected viewport shows the scene: with its
    camera and its renderer configuration. Drawing a viewport leaves its
    camera as the scene's active one, so the image does not depend on the
    viewport drawn last.
    */
    public void raytraceImage()
    {
        Viewport viewport = getDrawingArea().getViewportSet().getSelectedViewport();
        if ( viewport != null ) {
            scene.setActiveCamera(viewport.getActiveCamera());
            scene.getQualityTemplate().clone(viewport.getRendererConfiguration());
        }
        scene.raytrace(raytracedImage);
    }

    public void setRaytracedImage(RGBImageUncompressed raytracedImage)
    {
        this.raytracedImage = raytracedImage;
    }

    public RGBImageUncompressed getZbufferImage()
    {
        return zbufferImage;
    }

    public void setZbufferImage(RGBImageUncompressed zbufferImage)
    {
        this.zbufferImage = zbufferImage;
    }

    public int getRaytracedImageWidth()
    {
        return raytracedImageWidth;
    }

    public void setRaytracedImageWidth(int raytracedImageWidth)
    {
        this.raytracedImageWidth = raytracedImageWidth;
    }

    public int getRaytracedImageHeight()
    {
        return raytracedImageHeight;
    }

    public void setRaytracedImageHeight(int raytracedImageHeight)
    {
        this.raytracedImageHeight = raytracedImageHeight;
    }

    public RGBColorPalette getPalette()
    {
        return palette;
    }

    public void setPalette(RGBColorPalette palette)
    {
        this.palette = palette;
    }

    public boolean isWithVisualDebugRay()
    {
        return rayGizmo != null && rayGizmo.isVisible();
    }

    public void setWithVisualDebugRay(boolean withVisualDebugRay)
    {
        if ( rayGizmo != null ) {
            rayGizmo.setVisible(withVisualDebugRay);
        }
    }

    public Ray getVisualDebugRay()
    {
        if ( rayGizmo == null ) {
            return null;
        }
        return new Ray(rayGizmo.getPosition(), rayGizmo.getDirection());
    }

    public void setVisualDebugRay(Ray visualDebugRay)
    {
        if ( rayGizmo != null ) {
            rayGizmo.setRay(visualDebugRay, 0.0);
        }
    }

    public int getVisualDebugRayLevels()
    {
        return rayGizmo != null ? rayGizmo.getMaxNumOfReflections() : 0;
    }

    public void setVisualDebugRayLevels(int visualDebugRayLevels)
    {
        if ( rayGizmo != null ) {
            rayGizmo.setMaxNumOfReflections(visualDebugRayLevels);
        }
    }

    /**
    @return the camera control gizmo (ViewCube) presented over the selected
    viewport
    */
    public CameraControlGizmo getCameraControlGizmo()
    {
        return cameraControlGizmo;
    }

    public RayGizmo getRayGizmo()
    {
        return rayGizmo;
    }

    private Function<Ray, Intersection> makeRayGizmoIntersectionCallback()
    {
        return ray -> {
            if ( scene == null ) {
                return null;
            }

            Intersection closest = null;
            double closestT = Double.MAX_VALUE;

            for ( SimpleBody body : scene.getScene().getSimpleBodies() ) {
                RayHit hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
                if ( body.doIntersectionFirstHit(ray, hit) && hit.hasHitDistance() ) {
                    double t = hit.getHitDistance();
                    if ( t > VSDK.EPSILON && t < closestT ) {
                        closestT = t;
                        closest = new Intersection(t, hit.getPoint(), hit.getNormal());
                    }
                }
            }
            return closest;
        };
    }
}
