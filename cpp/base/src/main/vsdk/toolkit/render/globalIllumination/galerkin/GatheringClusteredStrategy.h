#ifndef __GATHERING_CLUSTERED_STRATEGY__
#define __GATHERING_CLUSTERED_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringStrategy.h"

class GatheringClusteredStrategy final : public GatheringStrategy {
  private:
    static double updatePotential(GalerkinElement *cluster);
    static void updateClusterDirectPotential(GalerkinElement *element, double potential_increment);

  public:
    GatheringClusteredStrategy();
    ~GatheringClusteredStrategy() final;

    bool doGatheringIteration(GalerkinState *galerkinState, bool directPotentialsUpdated, double epsilon) final;
};

#endif
