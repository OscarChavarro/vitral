#ifndef __GATHERING_CLUSTERED_STRATEGY__
#define __GATHERING_CLUSTERED_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringClusteredStrategy final : public GatheringStrategy {
  private:
    /// BORROW: `clusterRef`: valid during the call; never deleted here.
    static double updatePotential(GalerkinElement *clusterRef);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static void updateClusterDirectPotential(GalerkinElement *elementRef, double potential_increment);

  public:
    GatheringClusteredStrategy();
    ~GatheringClusteredStrategy() final;

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    bool doGatheringIteration(GalerkinState *galerkinStateRef, bool directPotentialsUpdated, double epsilon) final;
};

#endif
