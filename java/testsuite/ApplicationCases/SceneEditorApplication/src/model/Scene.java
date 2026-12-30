package model;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Set;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.ZBuffer;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.background.CubeMapBackground;
import vsdk.toolkit.environment.background.FixedBackground;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.io.geometry.EnvironmentPersistence;
import vsdk.toolkit.io.geometry.mit.ReaderMitScene;
import vsdk.toolkit.render.raytracing.DepthBufferMode;
import vsdk.toolkit.render.raytracing.ParallelRaytracer;
import model.selection.SelectionSet;

public class Scene
{
    /// Shared by all scenes: its threads (one per processor) are reused
    private static final ParallelRaytracer RAYTRACER = new ParallelRaytracer();

    private SimpleScene scene;

    //- 1. Camera ----------------------------------------------------------
    private Camera camera;
    private Camera activeCamera;

    //- 3. Background ------------------------------------------------------
    private SimpleBackground simpleBackground;
    private CubeMapBackground cubeMapBackground;
    private FixedBackground fixedBackground;
    private int selectedBackground;

    //- 4. Objects ---------------------------------------------------------
    /// Test corridor is drawn by the rendering technology, not stored here
    private boolean showCorridor;
    private ArrayList<SimpleBodyGroup> debugThingGroups;

    private SelectionSet selectedThings;
    private SelectionSet selectedLights;
    private SelectionSet selectedDebugThingGroups;
    /** Bodies deliberately hidden through the scene selector. */
    private final Set<SimpleBody> hiddenBodies =
        Collections.newSetFromMap(new IdentityHashMap<SimpleBody, Boolean>());

    // Others
    private RendererConfiguration qualityTemplate;
    /** True when this scene was read from a MIT .ray file. */
    private boolean importedMitScene;
    /** True while the background was supplied by an imported MIT .ray scene. */
    private boolean importedSceneBackground;
    private int acumObject = 1;
    /// Size factor of light gizmos, shared by rendering and picking
    private double lightGizmoScale = 1.0;

    public Scene()
    {
        scene = new SimpleScene();

        //-----------------------------------------------------------------
        debugThingGroups = new ArrayList<SimpleBodyGroup>();

        Matrix4x4d R = new Matrix4x4d();
        camera = new Camera();

        R = R.eulerAnglesRotation(Math.toRadians(45), Math.toRadians(-35), 0);
        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(R);

        activeCamera = camera;
        selectedThings = new SelectionSet(scene.getSimpleBodies());
        selectedLights = new SelectionSet(scene.getLights());
        selectedDebugThingGroups = new SelectionSet(debugThingGroups);

        //-----------------------------------------------------------------
        simpleBackground = new SimpleBackground();
        simpleBackground.setColor(0.49, 0.49, 0.49);

        cubeMapBackground = null;
        fixedBackground = null;

        selectedBackground = 0;

        //-----------------------------------------------------------------
        showCorridor = false;

        qualityTemplate = new RendererConfiguration();
        qualityTemplate.setSurfaces(true);
        qualityTemplate.setWires(false);
        importedMitScene = false;
        importedSceneBackground = false;
    }

    /**
    @return size factor of light gizmos, used both to draw and to pick them
    */
    public double getLightGizmoScale()
    {
        return lightGizmoScale;
    }

    /**
    @param lightGizmoScale new size factor of light gizmos
    */
    public void setLightGizmoScale(double lightGizmoScale)
    {
        this.lightGizmoScale = lightGizmoScale;
    }

    public boolean
    buildCubemap()
    {
        RGBAImageUncompressed front, right, back, left, down, up;

        try {
            System.out.print("Loading background: 1");
            front = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno0.jpg"));
            System.out.print("2");
            right = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno1.jpg"));
            System.out.print("3");
            back = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno2.jpg"));
            System.out.print("4");
            left = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno3.jpg"));
            System.out.print("5");
            down = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno4.jpg"));
            System.out.print("6");
            up = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno5.jpg"));
            System.out.println(" OK!");

            cubeMapBackground =
                new CubeMapBackground(camera,
                                      front, right, back, left, down, up);
        }
        catch (Exception e) {
            System.err.println(e);
            return false;
        }
        return true;
    }

    public boolean
    buildFixedmap()
    {
        RGBAImageUncompressed img;

        try {
            System.out.print("Loading background: ");
            img = ImagePersistence.importRGBA(
                        new File("../../../../etc/cubemaps/dorise1/entorno0.jpg"));
            System.out.println("OK!");

            fixedBackground = new FixedBackground(camera, img);
        }
        catch (Exception e) {
            System.err.println(e);
            return false;
        }
        return true;
    }

    public SimpleMaterial defaultMaterial()
    {
        SimpleMaterial m = new SimpleMaterial();

/*
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
        m = m.withPhongExponent(100.0);
*/

        m = m.withAmbient(new ColorRgb(0, 0, 0));
        m = m.withDiffuse(new ColorRgb(1, 1, 1));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
        m = m.withPhongExponent(40.0);


        return m;
    }

    public SimpleBody addThing(Geometry g)
    {
        SimpleBody thing;

        thing = new SimpleBody();
        thing.setGeometry(g);
        thing.setPosition(new Vector3Dd());
        thing.setRotation(new Matrix4x4d());
        thing.setRotationInverse(new Matrix4x4d());
        thing.setMaterial(defaultMaterial());
        thing.setName("Geometric object " + acumObject);
        scene.getSimpleBodies().add(thing);

        acumObject++;
        selectedThings.sync();
        return thing;
    }

    public boolean isHidden(SimpleBody body)
    {
        return hiddenBodies.contains(body);
    }

    public void setHidden(SimpleBody body, boolean hidden)
    {
        if ( hidden ) {
            hiddenBodies.add(body);
        }
        else {
            hiddenBodies.remove(body);
        }
    }

    public boolean doIntersectionFirstHit(Ray r, RayHit info)
    {
        int i;
        double nearestDistance = Float.MAX_VALUE;
        List<SimpleBody> things = scene.getSimpleBodies();
        boolean intersected = false;
        SimpleBody gi;
        RayHit ii = new RayHit();
        for ( i = 0; i < things.size(); i++ ) {
            gi = things.get(i);
            if ( isHidden(gi) ) continue;
            RayHit hit = new RayHit();
            if ( gi.doIntersectionFirstHit(r, hit) && hit.getRay().getT() < nearestDistance ) {
                ii.clone(hit);
                nearestDistance = hit.getRay().getT();
                r = hit.getRay();
                intersected = true;
            }
        }
        if ( intersected ) {
            r = r.withT(nearestDistance);
            info.clone(ii);
            return true;
        }
        return false;
    }

    /**
    Selects the next background, cycling over the three available ones.
    */
    public void rotateBackground()
    {
        // An explicit background choice takes precedence over the .ray one.
        importedSceneBackground = false;
        selectedBackground++;
        if ( selectedBackground > 2 ) {
            selectedBackground = 0;
        }
    }

    public void activateSelectedBackground()
    {
        Background currentBackground;

        if ( importedSceneBackground && !scene.getBackgrounds().isEmpty() ) {
            return;
        }

        currentBackground = simpleBackground;
        switch ( selectedBackground ) {
          case 2:
            if ( cubeMapBackground == null ) {
                buildCubemap();
            }
            if ( cubeMapBackground != null ) {
                cubeMapBackground.setCamera(activeCamera);
                currentBackground = cubeMapBackground;
            }
            break;
          case 1:
            if ( fixedBackground == null ) {
                buildFixedmap();
            }
            if ( fixedBackground != null ) {
                currentBackground = fixedBackground;
            }
            break;
        }

        ArrayList<Background> list;
        list = scene.getBackgrounds();
        if ( list.size() < 1 ) {
            list.add(currentBackground);
        }
        else {
            list.remove(0);
            list.add(0, currentBackground);
        }
        scene.setActiveBackgroundIndex(0);
    }

    /**
    Replaces the contents of this editor scene with the complete scene
    described by a MIT raytracing file.  It deliberately keeps this `Scene`
    instance: OpenGL renderers and selection editors retain a reference to
    it, so CPU and GPU always use exactly the same scene.

    Unlike the mesh importers, this preserves the camera, lights, materials
    and background, which are all part of a .ray scene.
    @param file MIT scene description file
    @throws Exception if the scene cannot be read
    */
    public void importMitScene(File file) throws Exception
    {
        SimpleScene imported = new SimpleScene();
        // By path, as the C++ port: the textures, bump maps and meshes a
        // scene names are relative to its file
        new ReaderMitScene().importEnvironment(file.getPath(), imported);

        // Do not assign `scene = imported`: the JOGL renderer owns this
        // Scene instance for its lifetime.  Replacing it makes CPU rendering
        // use the new scene while GPU rendering continues to draw the old
        // (now empty) one.
        scene.clearOwnedElements();
        int activeCameraIndex = imported.getActiveCameraIndex();
        int activeBackgroundIndex = imported.getActiveBackgroundIndex();
        // With the images and normal maps that textured, bump mapped and
        // cube map elements reference, as the C++ port does
        imported.transferOwnedElementsTo(scene);
        scene.setActiveCameraIndex(activeCameraIndex);
        scene.setActiveBackgroundIndex(activeBackgroundIndex);
        hiddenBodies.clear();

        camera = scene.getActiveCamera();
        activeCamera = camera;
        cubeMapBackground = null;
        fixedBackground = null;
        importedMitScene = true;
        importedSceneBackground = !scene.getBackgrounds().isEmpty();
        selectedBackground = 0;
        debugThingGroups.clear();
        selectedThings.sync();
        selectedThings.unselectAll();
        selectedLights.sync();
        selectedLights.unselectAll();
        selectedDebugThingGroups.sync();
        selectedDebugThingGroups.unselectAll();
        acumObject = scene.getSimpleBodies().size() + 1;
        optimizeRendererConfigurationForImportedScene();
    }

    /**
    Adds the contents of a scene file (3ds, obj, ply, VRML 97) to this
    scene. When the file brings cameras (VRML `Viewpoint`s), the first one
    becomes the active camera; when it brings a background, it is shown
    until another one is chosen in the editor.
    @param messages receives the warnings (see
    `EnvironmentPersistence.importEnvironment`)
    @return true when the file brought a camera, for the viewports to use it
    @throws IOException when the file can not be read or has an error (a
    VRML one then leaves the scene as it was)
    @throws Exception from the readers of the other formats
    */
    public boolean importEnvironment(File file, ArrayList<String> messages)
        throws Exception
    {
        int camerasBefore = scene.getCameras().size();
        int backgroundsBefore = scene.getBackgrounds().size();

        int bodiesBefore = scene.getSimpleBodies().size();
        EnvironmentPersistence.importEnvironment(file, scene, messages);
        // VRML shapes come with affine placements: the ones without a shear
        // get a rotation and a scale, for the gizmos
        for ( int i = bodiesBefore; i < scene.getSimpleBodies().size(); i++ ) {
            SimpleBody body = scene.getSimpleBodies().get(i);
            BodyPlacement.decomposeIfPossible(body);
            // Show the textures the file brought
            if ( body.getTexture() != null ) {
                qualityTemplate.setTexture(true);
            }
        }

        boolean withCamera = scene.getCameras().size() > camerasBefore;
        if ( withCamera ) {
            // VRML 97, 4.6.10: the first Viewpoint of the file is the bound one
            scene.setActiveCameraIndex(camerasBefore);
            activeCamera = scene.getActiveCamera();
        }
        if ( scene.getBackgrounds().size() > backgroundsBefore ) {
            // The importer made it the active one
            importedSceneBackground = true;
            if ( scene.getActiveBackground() instanceof CubeMapBackground cubemap ) {
                cubemap.setCamera(activeCamera);
            }
        }
        return withCamera;
    }

    /** Enables the material features that the offline MIT example enables. */
    private void optimizeRendererConfigurationForImportedScene()
    {
        boolean hasTextures = false;
        boolean hasNormalMaps = false;

        for ( SimpleBody body : scene.getSimpleBodies() ) {
            hasTextures |= body.getTexture() != null;
            hasNormalMaps |= body.getNormalMap() != null;
            if ( hasTextures && hasNormalMaps ) {
                break;
            }
        }
        qualityTemplate.setTexture(hasTextures);
        qualityTemplate.setBumpMap(hasNormalMaps);
        // As RaytracingOfflineExample: Gouraud shading does not perturb the
        // normals, Phong shading applies the bump maps
        if ( hasNormalMaps ) {
            qualityTemplate.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        }
    }

    public void print()
    {
        List<SimpleBody> things = scene.getSimpleBodies();
        int i;

        System.out.println("= SCENE REPORT ============================================================");
        System.out.println("Current camera:\n" +  activeCamera);
        System.out.println("Things in scene: " + things.size());
        for ( i = 0; i < things.size(); i++ ) {
            // A CSG body (of an imported .ray scene) has no geometry
            Object described = things.get(i).getGeometry() != null ?
                things.get(i).getGeometry() : things.get(i);
            System.out.println("  - Thing[" + i + "]: " + described.getClass().getName());
        }
        System.out.println("= END OF REPORT ===========================================================");
    }

    /**
    Raytraces the scene from the active camera, reporting the progress and the
    time in the console, and exports the result to `output.jpg`.
    @param out_Viewport image to fill; its size gives the resolution
    */
    public void raytrace(RGBImageUncompressed out_Viewport)
    {
        raytrace(out_Viewport, null, true);
    }

    /**
    Raytraces the scene from the active camera, silently: used to present a
    viewport in CPU render mode, once per frame.
    @param out_Viewport image to fill; its size gives the resolution
    */
    public void raytraceViewport(RGBImageUncompressed out_Viewport)
    {
        raytrace(out_Viewport, null, false);
    }

    /**
    Raytraces the scene from the active camera, silently, exporting also the
    depth of each pixel as OpenGL would store it for the same camera, so the
    image can be composited with rasterized elements (grid, gizmos...).
    @param out_Viewport image to fill; its size gives the resolution
    @param out_Depth depth buffer of the size of the image to fill with window
    space depth values in [0, 1]
    */
    public void raytraceViewport(RGBImageUncompressed out_Viewport, ZBuffer out_Depth)
    {
        raytrace(out_Viewport, out_Depth, false);
    }

    /**
    Raytraces with one thread per available processor (see
    `ParallelRaytracer`).
    @param out_Viewport image to fill
    @param out_Depth depth buffer to fill with OpenGL depth values, or null
    @param interactiveReport true to report progress and time in the console
    and export the result to `output.jpg`
    */
    private void raytrace(RGBImageUncompressed out_Viewport, ZBuffer out_Depth,
                          boolean interactiveReport)
    {
        int originalWidth;
        int originalHeight;

        originalWidth = (int)activeCamera.getViewportXSize();
        originalHeight = (int)activeCamera.getViewportYSize();
        if ( importedMitScene ) {
            // Match the offline MIT example: materials in a .ray file decide
            // whether texturing and normal maps participate in raytracing.
            optimizeRendererConfigurationForImportedScene();
        }
        CameraSnapshot cameraSnapshot = activeCamera.exportToCameraSnapshot(
            out_Viewport.getXSize(), out_Viewport.getYSize());

        //-----------------------------------------------------------------

        Background activeBackground;
        if ( importedSceneBackground && !scene.getBackgrounds().isEmpty() ) {
            activeBackground = scene.getActiveBackground();
        }
        else switch ( selectedBackground ) {
          case 2:
            if ( cubeMapBackground == null ) {
                buildCubemap();
            }
            if ( cubeMapBackground != null ) {
                activeBackground = cubeMapBackground;
            }
            else {
                activeBackground = simpleBackground;
            }
            break;
          case 1:
            if ( fixedBackground == null ) {
                buildFixedmap();
            }
            if ( fixedBackground != null ) {
                activeBackground = fixedBackground;
            }
            else {
                activeBackground = simpleBackground;
            }
            break;
          case 0: default:
            activeBackground = simpleBackground;
            break;
        }

        ArrayList<SimpleBody> visibleBodies = new ArrayList<SimpleBody>();
        for ( SimpleBody body : scene.getSimpleBodies() ) {
            if ( !isHidden(body) ) {
                visibleBodies.add(body);
            }
        }
        SimpleSceneSnapshot sceneSnapshot = new SimpleSceneSnapshot(visibleBodies,
            scene.getLights(), activeBackground, cameraSnapshot);
        long initialTime = System.currentTimeMillis();
        RAYTRACER.execute(out_Viewport, out_Depth,
            out_Depth != null ? DepthBufferMode.OPENGL_DEPTH : DepthBufferMode.NONE,
            qualityTemplate, sceneSnapshot, interactiveReport);
        long finalTime = System.currentTimeMillis();

        if ( interactiveReport ) {
            System.out.println("Image generated in " + (finalTime-initialTime) + " miliseconds.");

            File fd = new File("./output.jpg");

            System.out.print("Exporting result image to file: ");
            // The image stays in the viewport when it can not be written: the editor goes on
            if ( !ImagePersistence.exportJPG(fd, out_Viewport) ) {
                System.err.println("Error grabando la imagen!!");
            }
            else {
                System.out.println(" OK!");
                System.out.println("An image has been created in the file output.jpg");
            }
        }

        //-----------------------------------------------------------------
        activeCamera.updateViewportResize(originalWidth, originalHeight);
    }

    public SimpleScene getScene()
    {
        return scene;
    }

    public Camera getCamera()
    {
        return camera;
    }

    public Camera getActiveCamera()
    {
        return activeCamera;
    }

    public void setActiveCamera(Camera value)
    {
        activeCamera = value;
    }

    public SimpleBackground getSimpleBackground()
    {
        return simpleBackground;
    }

    public CubeMapBackground getCubeMapBackground()
    {
        return cubeMapBackground;
    }

    public FixedBackground getFixedBackground()
    {
        return fixedBackground;
    }

    public int getSelectedBackground()
    {
        return selectedBackground;
    }

    public boolean isShowCorridor()
    {
        return showCorridor;
    }

    public void setShowCorridor(boolean value)
    {
        showCorridor = value;
    }

    public ArrayList<SimpleBodyGroup> getDebugThingGroups()
    {
        return debugThingGroups;
    }

    public SelectionSet getSelectedThings()
    {
        return selectedThings;
    }

    public SelectionSet getSelectedLights()
    {
        return selectedLights;
    }

    public SelectionSet getSelectedDebugThingGroups()
    {
        return selectedDebugThingGroups;
    }

    public RendererConfiguration getQualityTemplate()
    {
        return qualityTemplate;
    }

    public void setQualityTemplate(RendererConfiguration value)
    {
        qualityTemplate = value;
    }
}
