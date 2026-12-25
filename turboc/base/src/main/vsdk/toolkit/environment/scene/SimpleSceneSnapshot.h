#ifndef __SIMPLE_SCENE_SNAPSHOT__
#define __SIMPLE_SCENE_SNAPSHOT__

#include "vsdk/toolkit/common/Entity.h"
#include "java/util/ArrayList.h"
class PreparedSimpleScene;
class SimpleBody;
class Light;
class Background;
class CameraSnapshot;

/**
Immutable scene container used by the raytracer for a consistent render pass.

Frozen once prepared: `SimpleRaytracer.prepareAccelerationStructures` builds
the acceleration structures of its bodies (`ParallelRaytracer` calls it
before starting its threads), and from then on the snapshot and everything
it references are only read, by any number of threads, until the render
pass ends. Changing a body, its geometry or a light during the pass is not
allowed; a later pass takes a new snapshot, or prepares this one again
before tracing.
*/
class SimpleSceneSnapshot : public Entity {
private:
    /// ARENA: bodies of the list given to the constructor, owned by its scene; they must outlive
    /// this snapshot; never deleted here.
    ArrayList<SimpleBody*> simpleBodies;
    /// BORROW: lights of the list given to the constructor, owned by its scene; they must outlive
    /// this snapshot.
    ArrayList<Light*> lights;
    /// BORROW: background of the scene; must outlive this snapshot; never deleted here.
    Background* backgroundRef;
    /// OWN: deleted in `SimpleSceneSnapshot::~SimpleSceneSnapshot`.
    CameraSnapshot* cameraSnapshot;
    /// OWN: deleted in `SimpleSceneSnapshot::prepare`, `SimpleSceneSnapshot::~SimpleSceneSnapshot`.
    PreparedSimpleScene* preparedScene; // Owned; null until prepared

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner); never deleted
    /// here.
    /// OWN: `cameraSnapshot`: ownership passes to this snapshot; deleted in the destructor.
    SimpleSceneSnapshot(
        ArrayList<SimpleBody*>& simpleBodies,
        ArrayList<Light*>& lights,
        Background* backgroundRef,
        CameraSnapshot* cameraSnapshot);

    ~SimpleSceneSnapshot();

    ArrayList<SimpleBody*>& getSimpleBodies();
    ArrayList<Light*>& getLights();
    /// BORROW (return): attribute `backgroundRef`; never deleted by the caller.
    Background* getBackground() const;
    /// BORROW (return): attribute `cameraSnapshot`; never deleted by the caller.
    CameraSnapshot* getCameraSnapshot() const;

    /**
    Bakes the tables of the ray queries (`PreparedSimpleScene`) from the
    current state of the bodies, unless they are already up to date. As the
    acceleration structures, single threaded and before the render pass.
    */
    void prepare();
    /** @return the tables, or null if they are missing or out of date */
    /// BORROW (return): attribute `preparedScene`; never deleted by the caller.
    const PreparedSimpleScene* getPreparedScene() const;
};

#endif
