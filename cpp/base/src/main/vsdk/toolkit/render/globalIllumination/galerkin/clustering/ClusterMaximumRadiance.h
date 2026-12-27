#ifndef __CLUSTER_MAXIMUM_RADIANCE__
#define __CLUSTER_MAXIMUM_RADIANCE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class GalerkinElement;

/**
The maximum, by component, of the radiance of the surface elements below each
cluster (what ClusterTraversalStrategy::maxRadiance computes), for all the
clusters at once. It is valid while the radiance does not change: during the
refinement of a Jacobi iteration, whose oracle asks for it for every link from
a cluster.
*/
class ClusterMaximumRadiance {
  private:
    java::ArrayList<ColorRgb> radianceOfNode; // By node of the cluster hierarchy

    /// BORROW: `elementRef`: valid during the call; never deleted here.
    ColorRgb
    computeRecursive(const GalerkinElement *elementRef);

  public:
    ClusterMaximumRadiance();

    /** Computes the maximum of the cluster and of the ones below it */
    /// BORROW: `topClusterRef`: valid during the call; never deleted here.
    void
    compute(const GalerkinElement *topClusterRef);

    void
    clear();

    /** @return whether the maximum of the cluster was computed */
    bool
    contains(int node) const;

    const ColorRgb &
    get(int node) const;
};

#endif
