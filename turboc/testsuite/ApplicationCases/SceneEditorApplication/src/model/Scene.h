#ifndef __SCENE_EDITOR_SCENE__
#define __SCENE_EDITOR_SCENE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/TreeSet.h"

#include "java/util/ArrayList.h"
#include "java/io/File.h"

class Background;
class Camera;
class CubemapBackground;
class Entity;
class FixedBackground;
class Geometry;
class ParallelRaytracer;
class Ray;
class RayHit;
class RendererConfiguration;
class RGBAImageUncompressed;
class RGBImageUncompressed;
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
    BOOLEAN importedMitScene;
    /// An imported scene background takes precedence until the user cycles it.
    BOOLEAN importedSceneBackground;
    /// Size factor of light gizmos, shared by rendering and picking
    double lightGizmoScale;

    /// Shared by all scenes: its threads (one per processor) are reused
    static ParallelRaytracer* getRaytracer();
    void raytrace(RGBImageUncompressed* outViewport, ZBuffer* outDepth,
                  BOOLEAN interactiveReport);
    /// Bodies hidden by the user (i.e. from the scene selector): they are
    /// neither drawn, picked nor raytraced
    TreeSet<SimpleBody*> hiddenBodies;
    /// Elements out of the lists that the edit history can not put back any
    /// more. They are kept until the end of the scene because the renderers
    /// keep data by the address of the geometries
    /// OWN: elements deleted in `Scene::~Scene`.
    ArrayList<Entity*> retiredElements;

    Scene(const Scene& other);
    Scene& operator=(const Scene& other);

public:
    SimpleScene* scene;

    //- 1. Camera ----------------------------------------------------------
    Camera* camera;
    Camera* activeCamera;

    //- 3. Background ------------------------------------------------------
    SimpleBackground* simpleBackground;
    CubemapBackground* cubemapBackground;
    FixedBackground* fixedBackground;
    /// The faces of the cube map (front, right, back, left, down, up), or
    /// empty when they are not loaded. They are kept until the end of the
    /// scene, also without a cube map background: the renderers keep
    /// textures by the address of the image
    /// OWN: elements deleted in `Scene::~Scene`, after the backgrounds.
    ArrayList<RGBAImageUncompressed*> cubemapImages;
    /// Kept as `cubemapImages`
    /// OWN: deleted in `Scene::~Scene`, after the backgrounds; may be null.
    RGBAImageUncompressed* fixedImage;
    int selectedBackground;

    //- 4. Objects ---------------------------------------------------------
    /// Test corridor is drawn by the rendering technology, not stored here
    BOOLEAN showCorridor;
    ArrayList<SimpleBodyGroup*> debugThingGroups;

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

    BOOLEAN buildCubemap();
    BOOLEAN buildFixedmap();
    static SimpleMaterial defaultMaterial();

    /**
    @param g geometry of the new body; the body takes its ownership
    @return the new body, owned by the scene
    */
    SimpleBody* addThing(Geometry* g);

    /**
    @return true if the body was hidden by the user
    */
    BOOLEAN isHidden(SimpleBody* body) const;

    /**
    Hides a body (it is neither drawn, picked nor raytraced) or shows it.
    */
    void setHidden(SimpleBody* body, BOOLEAN hidden);
    BOOLEAN doIntersectionFirstHit(const Ray& r, RayHit* info);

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
    void importMitScene(const File& file);

    /**
    Adds the contents of a scene file (3ds, obj, ply, VRML 97) to this
    scene. When the file brings cameras (VRML `Viewpoint`s), the first one
    becomes the active camera; when it brings a background, it is shown
    until another one is chosen in the editor.
    @param messages receives the warnings (see
    `EnvironmentPersistence::importEnvironment`)
    @param problem where Java and the C++ port throw an IOException (the
    file can not be read or has an error; a VRML one then leaves the scene
    as it was): receives why, and is left empty when the file is read
    @return true when the file brought a camera, for the viewports to use it
    */
    BOOLEAN importEnvironment(const File& file,
                              ArrayList<String>* messages, String* problem);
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

private:
    void optimizeRendererConfigurationForImportedScene();
    /// BORROW: `backgroundRef`: only compared; never deleted here.
    /// @return TRUE if it is one of the backgrounds that this editor makes
    BOOLEAN isEditorBackground(const Background* backgroundRef) const;
    /// Takes out of the list of `scene`, which would delete them, the
    /// backgrounds that belong to this editor
    void detachEditorBackgrounds();
    /// Deletes the cube map and fixed backgrounds, not their images
    void deleteEditorBackgrounds();
    /// Deletes the debug groups and their bodies, which this scene owns
    void deleteDebugThingGroups();
};

#endif
