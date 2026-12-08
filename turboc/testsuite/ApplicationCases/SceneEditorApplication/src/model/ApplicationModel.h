#ifndef __APPLICATION_MODEL__
#define __APPLICATION_MODEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/function/Function.h"
#include "java/util/function/Supplier.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "model/DrawingArea.h"
#include "model/GuiState.h"
#include "model/SceneLightFactory.h"
#include "model/history/EditHistory.h"

class Camera;
class Light;
class PointLight;
class RayGizmo;
class RGBColorPalette;
class RGBImageUncompressed;
class Scene;
class SimpleBody;
class ViewportSet;
class Widget;
class ZBuffer;

/**
Model of the scene editor application: the scene, the viewport sets (one per
display), the drawing area, the I18N context, the state of the GUI, the
edit history and the images produced by the renderers.

C++ port note: the model owns everything it references (scene, viewport
sets, I18N context, palette and images); replacing one of them deletes the
former one.
*/
class ApplicationModel {
private:
    /// Gives the edit history the scene currently edited (a lambda in the
    /// C++11 port)
    class SceneSource : public Supplier<Scene*> {
    public:
        explicit SceneSource(ApplicationModel* model) : model(model) {}
        virtual Scene* get();
    private:
        ApplicationModel* model;
    };

    /// Intersects the rays of the ray gizmo with the scene (a lambda in the
    /// C++11 port)
    class RayGizmoIntersector : public Function<const Ray&, class Intersection*> {
    public:
        explicit RayGizmoIntersector(ApplicationModel* model) : model(model) {}
        virtual class Intersection* apply(const Ray& ray);
    private:
        ApplicationModel* model;
    };

    Scene* scene;
    RGBImageUncompressed* raytracedImage;
    /// OpenGL depth of `raytracedImage` when it is shown in a viewport
    ZBuffer* raytracedDepth;
    RGBImageUncompressed* zbufferImage;
    int raytracedImageWidth;
    int raytracedImageHeight;
    RGBColorPalette* palette;
    RayGizmo* rayGizmo;
    /// ViewCube shown over the selected viewport, controlling its camera
    CameraControlGizmo cameraControlGizmo;
    Ray visualDebugRay;
    ArrayList<ViewportSet*> viewportSets;
    int activeViewportSetIndex;
    Widget* i18nContext;
    SceneLightFactory lightFactory;
    DrawingArea* drawingArea;
    GuiState guiState;
    // Must be built before the members that use them
    SceneSource sceneSource;
    RayGizmoIntersector rayGizmoIntersector;
    EditHistory editHistory;

    ApplicationModel(const ApplicationModel& other);
    ApplicationModel& operator=(const ApplicationModel& other);

public:
    // C++ port note: public for the nested classes of this class, which
    // legacy compilers (gcc 2.7.2, Turbo C++ 3.0) do not let read its
    // private members.
    class Intersection* makeRayGizmoIntersection(const Ray& ray);

    /**
    Creates the model with one standard `ViewportSet`. More sets can be
    added to support users working with several displays.
    */
    ApplicationModel();
    virtual ~ApplicationModel();

    /**
    @return state of the GUI that does not depend on the GUI technology
    */
    GuiState* getGuiState();

    /**
    @return the drawing area presenting the viewport set of the first
    display
    */
    DrawingArea* getDrawingArea() const;

    /**
    @return a read-only view of the viewport sets, one for each display
    */
    const ArrayList<ViewportSet*>& getViewportSets() const;

    /**
    @param viewportSet set to add, taking its ownership
    */
    void addViewportSet(ViewportSet* viewportSet);

    /**
    @return the I18N context (GUI definition in the current language) shared
    by the viewport sets, or null if there is none yet
    */
    Widget* getI18nContext() const;

    /**
    Sets the I18N context and propagates it to every viewport set, so they
    are presented with the messages of the language currently selected by
    the user. It must be called each time the GUI definition is loaded.
    @param i18nContext new context, owned by the model
    */
    void setI18nContext(Widget* i18nContext);
    int getActiveViewportSetIndex() const;
    void setActiveViewportSetIndex(int activeViewportSetIndex);

    /**
    @return the viewport set of the display currently receiving interaction
    */
    ViewportSet* getActiveViewportSet() const;
    Scene* getScene() const;

    /**
    Replaces the edited scene. The operations of the scene history belong to
    the former scene, so they are forgotten.
    @param scene the new scene, owned by the model
    */
    void setScene(Scene* scene);

    /** Copies an imported scene camera to each viewport perspective camera. */
    void useImportedSceneCameraInViewports();

    /**
    @return undo/redo history of the scene and of the views of the viewports
    */
    EditHistory* getEditHistory();
    Camera* getCamera() const;
    Camera* getActiveCamera() const;
    void setActiveCamera(Camera* activeCamera);
    ArrayList<Light*>& getLights();

    /**
    Adds a new point light to the scene, placed inside the view volume of a
    camera of the active viewport set (see `SceneLightFactory`).
    @return the added light (owned by the scene), or null if no viewport is
    visible
    */
    PointLight* addNewLight();
    ArrayList<SimpleBody*>& getSimpleBodies();

    /**
    @return window space (OpenGL) depth of each pixel of the raytraced image
    of a viewport in CPU render mode, or null if there is none
    */
    ZBuffer* getRaytracedDepth() const;
    void setRaytracedDepth(ZBuffer* raytracedDepth);
    RGBImageUncompressed* getRaytracedImage() const;
    void setRaytracedImage(RGBImageUncompressed* raytracedImage);
    /**
    Raytraces the full image (Rendering menu, automation services) in
    `getRaytracedImage` as the selected viewport shows the scene: with its
    camera and its renderer configuration. Drawing a viewport leaves its
    camera as the scene's active one, so the image does not depend on the
    viewport drawn last.
    */
    void raytraceImage();
    RGBImageUncompressed* getZbufferImage() const;
    void setZbufferImage(RGBImageUncompressed* zbufferImage);
    int getRaytracedImageWidth() const;
    void setRaytracedImageWidth(int raytracedImageWidth);
    int getRaytracedImageHeight() const;
    void setRaytracedImageHeight(int raytracedImageHeight);
    RGBColorPalette* getPalette() const;
    void setPalette(RGBColorPalette* palette);
    BOOLEAN isWithVisualDebugRay() const;
    void setWithVisualDebugRay(BOOLEAN withVisualDebugRay);

    /**
    @return the ray to debug visually, or null if there is none
    */
    const Ray* getVisualDebugRay() const;

    /**
    @param visualDebugRay ray to debug visually (copied), or null
    */
    void setVisualDebugRay(const Ray* visualDebugRay);
    int getVisualDebugRayLevels() const;
    void setVisualDebugRayLevels(int visualDebugRayLevels);

    /**
    @return the camera control gizmo (ViewCube) presented over the selected
    viewport
    */
    CameraControlGizmo* getCameraControlGizmo();

    RayGizmo* getRayGizmo() const;
};

#endif
