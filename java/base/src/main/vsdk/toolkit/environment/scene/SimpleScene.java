package vsdk.toolkit.environment.scene;
import java.io.Serial;

// Java basic classes
import java.util.ArrayList;

// VSDK Classes
import vsdk.toolkit.common.Entity;
import vsdk.toolkit.environment.background.Background;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.NormalMap;

public class SimpleScene extends Entity
{
    @Serial private static final long serialVersionUID = 20100901L;

    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`, `SimpleScene.setSimpleBodies`.
    private ArrayList<SimpleBody> simpleBodies;
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`, `SimpleScene.setLights`.
    private ArrayList<Light> lights;
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`, `SimpleScene.setBackgrounds`.
    private ArrayList<Background> backgrounds;
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`, `SimpleScene.setCameras`.
    private ArrayList<Camera> cameras;
    // Resources shared by reference among bodies and backgrounds.
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`, after the bodies.
    private ArrayList<Geometry> geometries;
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`.
    private ArrayList<Image> images;
    /// OWN: the elements belong to this object; released with it, or in
    /// `SimpleScene.clearOwnedElements`.
    private ArrayList<NormalMap> normalMaps;
    private int activeCameraIndex;
    private int activeBackgroundIndex;

    public SimpleScene()
    {
        simpleBodies = new ArrayList<SimpleBody>();
        lights = new ArrayList<Light>();
        backgrounds = new ArrayList<Background>();
        cameras = new ArrayList<Camera>();
        geometries = new ArrayList<Geometry>();
        images = new ArrayList<Image>();
        normalMaps = new ArrayList<NormalMap>();
    }

    /**
    Removes the bodies, lights, backgrounds, cameras and shared resources of
    the scene and resets the active indices (cpp `clearOwnedElements`, which
    also releases them).
    */
    public void clearOwnedElements()
    {
        simpleBodies.clear();
        lights.clear();
        backgrounds.clear();
        cameras.clear();
        geometries.clear();
        images.clear();
        normalMaps.clear();

        activeCameraIndex = 0;
        activeBackgroundIndex = 0;
    }

    /**
    Gives every element this scene owns (bodies, lights, backgrounds,
    cameras, and the geometries, images and normal maps they reference) to `targetRef`,
    after the ones it has; this scene is left empty, as
    `clearOwnedElements` leaves it. The active camera and background
    indexes of `targetRef` are not changed.
    */
    /// BORROW: `targetRef`: valid during the call.
    public void transferOwnedElementsTo(SimpleScene targetRef)
    {
        targetRef.simpleBodies.addAll(simpleBodies);
        targetRef.lights.addAll(lights);
        targetRef.backgrounds.addAll(backgrounds);
        targetRef.cameras.addAll(cameras);
        transferSharedResourcesTo(targetRef);

        simpleBodies.clear();
        lights.clear();
        backgrounds.clear();
        cameras.clear();

        activeCameraIndex = 0;
        activeBackgroundIndex = 0;
    }

    /**
    Gives only the shared geometries, images and normal maps of this scene to `targetRef`,
    for the bodies that use them and that were already moved there.
    */
    /// BORROW: `targetRef`: valid during the call.
    public void transferSharedResourcesTo(SimpleScene targetRef)
    {
        targetRef.geometries.addAll(geometries);
        targetRef.images.addAll(images);
        targetRef.normalMaps.addAll(normalMaps);

        geometries.clear();
        images.clear();
        normalMaps.clear();
    }

    public int getActiveCameraIndex()
    {
        return activeCameraIndex;
    }

    public int getActiveBackgroundIndex()
    {
        return activeBackgroundIndex;
    }

    public void setActiveCameraIndex(int i)
    {
        activeCameraIndex = i;
    }

    public void setActiveBackgroundIndex(int i)
    {
        activeBackgroundIndex = i;
    }

    /// OWN: `b`: ownership passes to `simpleBodies`; released in `SimpleScene.clearOwnedElements`.
    public void addBody(SimpleBody b)
    {
        simpleBodies.add(b);
    }

    /// OWN: `c`: ownership passes to `cameras`; released in `SimpleScene.clearOwnedElements`.
    public void addCamera(Camera c)
    {
        cameras.add(c);
    }

    /// OWN: `b`: ownership passes to `backgrounds`; released in `SimpleScene.clearOwnedElements`.
    public void addBackground(Background b)
    {
        backgrounds.add(b);
    }

    /// OWN: `l`: ownership passes to `lights`; released in `SimpleScene.clearOwnedElements`.
    public void addLight(Light l)
    {
        l.setId(lights.size());
        lights.add(l);
    }

    /**
    Takes ownership of an image that bodies (`SimpleBody.setTextureReference`)
    or backgrounds reference; it is released with the scene's other elements.
    */
    /// OWN: `image`: ownership passes to `images`; released in `SimpleScene.clearOwnedElements`.
    public void addImage(Image image) { images.add(image); }

    /**
    Takes ownership of a normal map that bodies reference
    (`SimpleBody.setNormalMapReference`).
    */
    /// OWN: `normalMap`: ownership passes to `normalMaps`; released in
    /// `SimpleScene.clearOwnedElements`.
    public void addNormalMap(NormalMap normalMap) { normalMaps.add(normalMap); }

    /**
    Takes ownership of a geometry that several bodies can reference
    (`SimpleBody.setGeometryReference`); it is released with the scene's
    other elements.
    */
    /// OWN: `geometry`: ownership passes to `geometries`; released in
    /// `SimpleScene.clearOwnedElements`.
    public void addGeometry(Geometry geometry) { geometries.add(geometry); }

    public ArrayList<Geometry> getGeometries() { return geometries; }

    public ArrayList<Image> getImages() { return images; }

    public ArrayList<NormalMap> getNormalMaps() { return normalMaps; }

    public ArrayList<SimpleBody> getSimpleBodies()
    {
        return simpleBodies;
    }

    public ArrayList<Light> getLights()
    {
        return lights;
    }

    public ArrayList<Background> getBackgrounds()
    {
        return backgrounds;
    }

    public ArrayList<Camera> getCameras()
    {
        return cameras;
    }

    public void setSimpleBodies(ArrayList<SimpleBody> simpleBodies)
    {
        this.simpleBodies = simpleBodies;
    }

    public void setLights(ArrayList<Light> lights)
    {
        this.lights = lights;
        for ( int i = 0; i < this.lights.size(); i++ ) {
            this.lights.get(i).setId(i);
        }
    }

    public void setBackgrounds(ArrayList<Background> backgrounds)
    {
        this.backgrounds = backgrounds;
    }

    /// BORROW (return): element of `backgrounds`.
    public Background getActiveBackground()
    {
        return backgrounds.get(activeBackgroundIndex);
    }

    /// BORROW (return): element of `cameras`.
    public Camera getActiveCamera()
    {
        return cameras.get(activeCameraIndex);
    }

    public void setCameras(ArrayList<Camera> cameras)
    {
        this.cameras = cameras;
    }

    /// OWN (return): new object; the caller holds it.
    public SimpleSceneSnapshot exportToSimpleSceneSnapshot()
    {
        return exportToSimpleSceneSnapshot(
            getActiveCamera().exportToCameraSnapshot(),
            getActiveBackground());
    }

    /// OWN (return): new object; the caller holds it.
    public SimpleSceneSnapshot exportToSimpleSceneSnapshot(
        int viewportXSize,
        int viewportYSize)
    {
        return exportToSimpleSceneSnapshot(
            getActiveCamera().exportToCameraSnapshot(viewportXSize, viewportYSize),
            getActiveBackground());
    }

    /// OWN: `cameraSnapshot`: ownership passes to the new snapshot; released with it.
    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner).
    /// OWN (return): new object; the caller holds it.
    public SimpleSceneSnapshot exportToSimpleSceneSnapshot(
        CameraSnapshot cameraSnapshot,
        Background backgroundRef)
    {
        return new SimpleSceneSnapshot(
            simpleBodies,
            lights,
            backgroundRef,
            cameraSnapshot);
    }
}
