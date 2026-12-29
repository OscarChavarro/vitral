#ifndef __SURFACE_OCTREE_SET__
#define __SURFACE_OCTREE_SET__

#include "java/util/ArrayList.h"

class SurfaceOctree;
class PreparedSimpleScene;

/**
The octrees of the bodies of a scene, built once for each image and then only
read by the threads that render it. The bodies without a box, or without a
field with bounds, have none.
*/
class SurfaceOctreeSet {
  private:
    /// OWN: elements deleted in `SurfaceOctreeSet::~SurfaceOctreeSet`; some are null.
    java::ArrayList<SurfaceOctree*> octrees;

    SurfaceOctreeSet(const SurfaceOctreeSet& other);
    SurfaceOctreeSet& operator=(const SurfaceOctreeSet& other);

  public:
    /** @param withIntervals how the empty boxes are discarded, see `SurfaceOctree` */
    SurfaceOctreeSet(const PreparedSimpleScene& scene, int initialLevels, bool withIntervals = false);
    ~SurfaceOctreeSet();

    /** @return the octree of a body of the scene, in the coordinates of its geometry, or null */
    /// BORROW (return): element of `octrees`; never deleted by the caller.
    const SurfaceOctree* getOctree(int body) const { return octrees.get(body); }
};

#endif
