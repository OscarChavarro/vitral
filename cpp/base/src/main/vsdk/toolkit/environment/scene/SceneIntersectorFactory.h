#ifndef __SCENE_INTERSECTOR_FACTORY__
#define __SCENE_INTERSECTOR_FACTORY__

class PreparedSimpleScene;
class SceneIntersector;

/**
Creates the intersector of a render pass. Each thread creates its own, so an
intersector is never shared between threads; the factory is, and is only read.
*/
class SceneIntersectorFactory {
  public:
    virtual ~SceneIntersectorFactory() {}

    /**
    @param scene the bodies to intersect; it outlives the intersector
    */
    /// OWN (return): new object; the caller deletes it.
    virtual SceneIntersector* create(const PreparedSimpleScene& scene) const = 0;
};

#endif
