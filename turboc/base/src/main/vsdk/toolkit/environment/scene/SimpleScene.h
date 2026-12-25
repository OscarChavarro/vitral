#ifndef __SIMPLE_SCENE__
#define __SIMPLE_SCENE__

#include "vsdk/toolkit/common/Entity.h"
#include "java/util/ArrayList.h"
class SimpleBody;
class Light;
class Background;
class Camera;
class Geometry;
class CameraSnapshot;
class Image;
class NormalMap;
class SimpleSceneSnapshot;

class SimpleScene : public Entity {
private:
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`, `SimpleScene::setSimpleBodies`.
    ArrayList<SimpleBody*> simpleBodies;
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`, `SimpleScene::setLights`.
    ArrayList<Light*> lights;
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`, `SimpleScene::setBackgrounds`.
    ArrayList<Background*> backgrounds;
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`, `SimpleScene::setCameras`.
    ArrayList<Camera*> cameras;
    // Resources shared by reference among bodies and backgrounds.
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`, after the bodies.
    ArrayList<Geometry*> geometries;
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`.
    ArrayList<Image*> images;
    /// OWN: elements deleted in `SimpleScene::clearOwnedElements`.
    ArrayList<NormalMap*> normalMaps;
    int activeCameraIndex;
    int activeBackgroundIndex;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    SimpleScene();
    virtual ~SimpleScene();

    void clearOwnedElements();
    /**
    Gives every element this scene owns (bodies, lights, backgrounds,
    cameras, and the geometries, images and normal maps they reference) to `targetRef`,
    after the ones it has; this scene is left empty, as
    `clearOwnedElements` leaves it, and deletes none of them. The active
    camera and background indexes of `targetRef` are not changed.
    */
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    void transferOwnedElementsTo(SimpleScene* targetRef);
    /**
    Gives only the shared geometries, images and normal maps of this scene to `targetRef`,
    for the bodies that use them and that were already moved there.
    */
    /// BORROW: `targetRef`: valid during the call; never deleted here.
    void transferSharedResourcesTo(SimpleScene* targetRef);

    int getActiveCameraIndex() const;
    int getActiveBackgroundIndex() const;
    void setActiveCameraIndex(int i);
    void setActiveBackgroundIndex(int i);

    /// OWN: `b`: ownership passes to `simpleBodies`; deleted in `SimpleScene::clearOwnedElements`.
    void addBody(SimpleBody* b);
    /// OWN: `c`: ownership passes to `cameras`; deleted in `SimpleScene::clearOwnedElements`.
    void addCamera(Camera* c);
    /// OWN: `b`: ownership passes to `backgrounds`; deleted in `SimpleScene::clearOwnedElements`.
    void addBackground(Background* b);
    /// OWN: `l`: ownership passes to `lights`; deleted in `SimpleScene::clearOwnedElements`.
    void addLight(Light* l);
    /**
    Takes ownership of an image that bodies (`SimpleBody::setTextureReference`)
    or backgrounds reference; it is deleted with the scene's other elements.
    */
    /// OWN: `image`: ownership passes to `images`; deleted in `SimpleScene::clearOwnedElements`.
    void addImage(Image* image);
    /**
    Takes ownership of a normal map that bodies reference
    (`SimpleBody::setNormalMapReference`).
    */
    /// OWN: `normalMap`: ownership passes to `normalMaps`; deleted in
    /// `SimpleScene::clearOwnedElements`.
    void addNormalMap(NormalMap* normalMap);
    /**
    Takes ownership of a geometry that several bodies can reference
    (`SimpleBody::setGeometryReference`); it is deleted with the scene's
    other elements.
    */
    /// OWN: `geometry`: ownership passes to `geometries`; deleted in
    /// `SimpleScene::clearOwnedElements`.
    void addGeometry(Geometry* geometry);
    const ArrayList<Geometry*>& getGeometries() const { return geometries; }
    const ArrayList<Image*>& getImages() const { return images; }
    const ArrayList<NormalMap*>& getNormalMaps() const { return normalMaps; }

    ArrayList<SimpleBody*>& getSimpleBodies();
    const ArrayList<SimpleBody*>& getSimpleBodies() const { return simpleBodies; }
    ArrayList<Light*>& getLights();
    const ArrayList<Light*>& getLights() const { return lights; }
    ArrayList<Background*>& getBackgrounds();
    const ArrayList<Background*>& getBackgrounds() const { return backgrounds; }
    ArrayList<Camera*>& getCameras();
    const ArrayList<Camera*>& getCameras() const { return cameras; }

    void setSimpleBodies(ArrayList<SimpleBody*>& simpleBodies);
    void setLights(ArrayList<Light*>& lights);
    void setBackgrounds(ArrayList<Background*>& backgrounds);
    void setCameras(ArrayList<Camera*>& cameras);

    /// BORROW (return): element of `backgrounds`; never deleted by the caller.
    Background* getActiveBackground() const;
    /// BORROW (return): element of `cameras`; never deleted by the caller.
    Camera* getActiveCamera() const;

    /// OWN (return): new object; the caller deletes it.
    virtual SimpleSceneSnapshot* exportToSimpleSceneSnapshot();
    /// OWN (return): new object; the caller deletes it.
    virtual SimpleSceneSnapshot* exportToSimpleSceneSnapshot(int viewportXSize, int viewportYSize);
    /// OWN: `cameraSnapshot`: ownership passes to the new snapshot; deleted in
    /// `SimpleSceneSnapshot::~SimpleSceneSnapshot`.
    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner); never deleted
    /// here.
    /// OWN (return): new object; the caller deletes it.
    SimpleSceneSnapshot* exportToSimpleSceneSnapshot(CameraSnapshot* cameraSnapshot, Background* backgroundRef);
};

#endif
