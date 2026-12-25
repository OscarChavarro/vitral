#ifndef __PROJECTED_AREA_ACCUMULATOR__
#define __PROJECTED_AREA_ACCUMULATOR__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class ProjectedAreaAccumulator final : public ClusterLeafOperation {
  private:
    double totalProjectedArea;

  public:
    ProjectedAreaAccumulator();
    ~ProjectedAreaAccumulator() final;

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon) final;
    double getTotalProjectedArea() const;
};

#endif
