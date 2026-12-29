#ifndef __RAYMARCHING_INTERSECTOR_FACTORY__
#define __RAYMARCHING_INTERSECTOR_FACTORY__

#include "vsdk/toolkit/environment/scene/SceneIntersectorFactory.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctreeSet.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"

/**
Gives to each thread of a render its `RaymarchingIntersector`, and shares among
them what is computed once for the scene
*/
class RaymarchingIntersectorFactory final : public SceneIntersectorFactory {
  private:
    RaymarchingConfiguration configuration;
    /// OWN: deleted in `RaymarchingIntersectorFactory::~RaymarchingIntersectorFactory`; null when the
    /// method does not use it.
    SurfaceOctreeSet* octrees;

    RaymarchingIntersectorFactory(const RaymarchingIntersectorFactory& other);
    RaymarchingIntersectorFactory& operator=(const RaymarchingIntersectorFactory& other);

  public:
    /** @param scene the one of the render: its bodies must not change until it ends */
    RaymarchingIntersectorFactory(const RaymarchingConfiguration& configuration, const PreparedSimpleScene& scene)
        : configuration(configuration),
          octrees(RaymarchingMethodUtil::isolatesRoots(configuration.getMethod()) ?
              new SurfaceOctreeSet(scene, configuration.getPruningLevels(),
                  configuration.getMethod() == RaymarchingMethod::INTERVAL_ARITHMETIC) : nullptr) {}

    ~RaymarchingIntersectorFactory() override { delete octrees; }

    /// OWN (return): new object; the caller deletes it.
    SceneIntersector* create(const PreparedSimpleScene& scene) const override
    {
        return new RaymarchingIntersector(scene, configuration, octrees);
    }
};

#endif
