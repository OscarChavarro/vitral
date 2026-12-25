#ifndef __BINNED_SAH_TRAVERSAL_WORKSPACE__
#define __BINNED_SAH_TRAVERSAL_WORKSPACE__

#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"

/**
Scratch of the `BinnedSahHierarchy` traversals of one thread: a node stack
and a distance stack of `BinnedSahHierarchy::STACK_SIZE` entries for each
nesting level of a query (a traversal over the instances of a scene calls
the traversal over the meshes of a group, which calls the traversal over the
triangles of a mesh).

Caller-owned and reusable: one workspace per thread, never shared between
concurrent queries, so the hierarchies are only read by their queries. A
query without a workspace (nullptr) uses a temporary one (cold callers only).
*/
class RaytraceCounters;

class BinnedSahTraversalWorkspace {
  public:
    /** Level of a traversal over the instances of a scene */
    static const int INSTANCE_LEVEL = 0;
    /** Level of a traversal over the meshes of a group */
    static const int MESH_LEVEL = 1;
    /** Level of a traversal over the triangles of a mesh */
    static const int TRIANGLE_LEVEL = 2;
    /** Number of levels */
    static const int LEVELS = 3;

  private:
    int nodeStacks[LEVELS][BinnedSahHierarchy::STACK_SIZE];
    double distanceStacks[LEVELS][BinnedSahHierarchy::STACK_SIZE];
    /// BORROW: counters of the `RayQueryWorkspace` that holds this object, may be null; never
    /// deleted here.
    RaytraceCounters *statisticsRef;

  public:
    /**
    @param inStatisticsRef counters the traversals report to (those of the
    owning `RayQueryWorkspace`), or null for `RaytraceStatistics` (a
    temporary workspace, or one kept by a `SpatialIndexWorkspace`)
    */
    /// BORROW: `inStatisticsRef`: kept in attribute `statisticsRef` (see its owner); never deleted
    /// here.
    explicit BinnedSahTraversalWorkspace(RaytraceCounters *inStatisticsRef = nullptr);

    /** @return counters of the traversals, or null for `RaytraceStatistics` */
    /// BORROW (return): attribute `statisticsRef`; never deleted by the caller.
    RaytraceCounters *getStatistics() const;

    /** @return the node stack of a level (`STACK_SIZE` entries) */
    /// BORROW (return): element of `nodeStacks`; never deleted by the caller.
    int *getNodeStack(int level);

    /** @return the distance stack of a level (`STACK_SIZE` entries) */
    /// BORROW (return): element of `distanceStacks`; never deleted by the caller.
    double *getDistanceStack(int level);
};

#endif
