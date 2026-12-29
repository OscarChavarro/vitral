#ifndef __SCENE_EDITOR_SCENE__
#define __SCENE_EDITOR_SCENE__

#include "java/util/TreeSet.h"

#include "java/util/ArrayList.h"
#include "java/io/File.h"

class Camera;
class Background;
class CubeMapBackground;
class FixedBackground;
class Geometry;
#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
class GpuSceneRaytracer;
class ParallelRaymarcher;
class ParallelRaytracer;
class Ray;
class RayHit;
class RendererConfiguration;
class RGBAImageUncompressed;
class RGBImageUncompressed;
class Entity;
class SelectionSet;
class SimpleBackground;
class SimpleBody;
class SimpleBodyGroup;
class SimpleMaterial;
class SimpleScene;
class ZBuffer;

/**
Scene edited by the application: the vitral `SimpleScene` (bodies, lights,
scene cameras and backgrounds), the editor camera, the backgrounds that can
be selected, the debug body groups and the selection sets over them.

C++ port notes: fields are public as in the Java version. The scene owns
everything it references. The elements out of its lists belong to the edit
history while it can put them back, and then to this scene (see `retire`).
*/
class Scene {
private:
    int acumObject;
    /// True when the contents were replaced by a MIT ray tracing scene.
    bool importedMitScene;
    /// An imported scene background takes precedence until the user cycles it.
    bool importedSceneBackground;
    /// Size factor of light gizmos, shared by rendering and picking
    double lightGizmoScale;

    /// Shared by all scenes: its threads (one per processor) are reused
    static ParallelRaytracer* getRaytracer();
    static ParallelRaymarcher* getRaymarcher();
    /// Shared by all scenes, or null in the editors without one
    static GpuSceneRaytracer* gpuRaytracer;
    static RaymarchingConfiguration raymarchingConfiguration;
    /// Who computes the images (`Viewport::RENDER_MODE_*`), and the content
    /// generation of the scene
    int imageRenderMode;
    long long gpuGeneration;
    java::String gpuFailure;
    /// Last list told of the bodies that raymarching does not draw
    java::String bodiesNotMarched;
    void reportBodiesNotMarched(const java::ArrayList<SimpleBody*>& bodies);
    void raytrace(RGBImageUncompressed* outViewport, ZBuffer* outDepth,
                  bool interactiveReport);
    /// Bodies hidden by the user (i.e. from the scene selector): they are
    /// neither drawn, picked nor raytraced
    java::TreeSet<SimpleBody*> hiddenBodies;
    /// Elements out of the lists that the edit history can not put back any
    /// more. They are kept until the end of the scene because the renderers
    /// keep data by the address of the geometries
    /// OWN: elements deleted in `Scene::~Scene`.
    java::ArrayList<Entity*> retiredElements;

    Scene(const Scene& other);
    Scene& operator=(const Scene& other);

public:
    SimpleScene* scene;

    //- 1. Camera ----------------------------------------------------------
    Camera* camera;
    Camera* activeCamera;

    //- 3. Background ------------------------------------------------------
    SimpleBackground* simpleBackground;
    CubeMapBackground* cubeMapBackground;
    FixedBackground* fixedBackground;
    /// The faces of the cube map (front, right, back, left, down, up), or
    /// empty when they are not loaded. They are kept until the end of the
    /// scene, also without a cube map background: the renderers keep
    /// textures by the address of the image
    /// OWN: elements deleted in `Scene::~Scene`, after the backgrounds.
    java::ArrayList<RGBAImageUncompressed*> cubemapImages;
    /// Kept as `cubemapImages`
    /// OWN: deleted in `Scene::~Scene`, after the backgrounds; may be null.
    RGBAImageUncompressed* fixedImage;
    int selectedBackground;

    //- 4. Objects ---------------------------------------------------------
    /// Test corridor is drawn by the rendering technology, not stored here
    bool showCorridor;
    java::ArrayList<SimpleBodyGroup*> debugThingGroups;

    SelectionSet* selectedThings;
    SelectionSet* selectedLights;
    SelectionSet* selectedDebugThingGroups;

    // Others
    RendererConfiguration* qualityTemplate;

    Scene();
    virtual ~Scene();

    /**
    Takes an element that is in no list of the scene and that nobody will
    put back.
    */
    /// OWN: `element`: ownership passes to `retiredElements`; deleted in `Scene::~Scene`.
    void retire(Entity* element);

    /**
    @return size factor of light gizmos, used both to draw and to pick them
    */
    double getLightGizmoScale() const;

    /**
    @param lightGizmoScale new size factor of light gizmos
    */
    void setLightGizmoScale(double lightGizmoScale);

    bool buildCubemap();
    bool buildFixedmap();
    static SimpleMaterial defaultMaterial();

    /**
    @param g geometry of the new body; the body takes its ownership
    @return the new body, owned by the scene
    */
    SimpleBody* addThing(Geometry* g);

    /**
    @return true if the body was hidden by the user
    */
    bool isHidden(SimpleBody* body) const;

    /**
    Hides a body (it is neither drawn, picked nor raytraced) or shows it.
    */
    void setHidden(SimpleBody* body, bool hidden);
    bool doIntersectionFirstHit(const Ray& r, RayHit* info);

    /**
    Selects the next background, cycling over the three available ones.
    */
    void rotateBackground();
    void activateSelectedBackground();

    /**
    Replaces the contents of this editor scene with a complete MIT `.ray`
    scene.  The `SimpleScene` object itself deliberately remains the same:
    renderers and selection editors retain references to it.
    */
    void importMitScene(const java::File& file);

    /**
    Adds the contents of a scene file (3ds, obj, ply, VRML 97) to this
    scene. When the file brings cameras (VRML `Viewpoint`s), the first one
    becomes the active camera; when it brings a background, it is shown
    until another one is chosen in the editor.
    @param messages receives the warnings (see
    `EnvironmentPersistence::importEnvironment`)
    @return true when the file brought a camera, for the viewports to use it
    @throws java::IOException when the file can not be read or has an
    error (a VRML one then leaves the scene as it was)
    */
    bool importEnvironment(const java::File& file,
                           java::ArrayList<java::String>* messages);
    void print();

    /**
    Raytraces the scene from the active camera, reporting the progress and
    the time in the console, and exports the result to `output.jpg`.
    @param outViewport image to fill; its size gives the resolution
    */
    void raytrace(RGBImageUncompressed* outViewport);

    /**
    Raytraces the scene from the active camera, silently: used to present a
    viewport in CPU render mode, once per frame.
    @param outViewport image to fill; its size gives the resolution
    */
    void raytraceViewport(RGBImageUncompressed* outViewport);

    /**
    Raytraces the scene from the active camera, silently, exporting also the
    depth of each pixel as OpenGL would store it for the same camera, so the
    image can be composited with rasterized elements (grid, gizmos...).
    @param outViewport image to fill; its size gives the resolution
    @param outDepth depth buffer of the size of the image to fill with
    window space depth values in [0, 1]
    */
    void raytraceViewport(RGBImageUncompressed* outViewport,
                          ZBuffer* outDepth);

    /**
    @param raytracer raytracer for `setImageRenderMode` (owned by the
    application), or null
    */
    static void setGpuRaytracer(GpuSceneRaytracer* raytracer);
    static GpuSceneRaytracer* getGpuRaytracer();

    /** How the rays of the raymarching mode advance, in all the scenes */
    static void setRaymarchingMethod(RaymarchingMethod method);
    static RaymarchingMethod getRaymarchingMethod();

    /** Levels of the regions that simplify the constructive solids in raymarching, or 0 without them */
    static void setRaymarchingRegionLevels(int levels);
    static int getRaymarchingRegionLevels();

    /**
    Selects who computes the next images of the scene. A scene that the GPU
    can not raytrace is raytraced by the processor, telling it in the
    console, and so are the bodies that raymarching can not draw.
    @param renderMode an image mode of `Viewport`; the other ones, and that of
    the GPU without a `GpuSceneRaytracer`, give raytracing in the processor
    @param generation see `GpuSceneRaytracer::execute`
    */
    void setImageRenderMode(int renderMode, long long generation);
    int getImageRenderMode() const;

private:
    void optimizeRendererConfigurationForImportedScene();
    /// Deletes the cube map and fixed backgrounds, not their images
    void deleteEditorBackgrounds();
    /// BORROW: `backgroundRef`: only compared; never deleted here.
    /// @return true if it is one of the backgrounds that this editor makes
    bool isEditorBackground(const Background* backgroundRef) const;
    /// Takes out of the list of `scene`, which would delete them, the
    /// backgrounds that belong to this editor
    void detachEditorBackgrounds();
    /// Deletes the debug groups and their bodies, which this scene owns
    void deleteDebugThingGroups();
};

#endif
