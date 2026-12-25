#ifndef __MAXIMUM_RADIANCE_ACCUMULATOR__
#define __MAXIMUM_RADIANCE_ACCUMULATOR__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class MaximumRadianceAccumulator final : public ClusterLeafOperation {
  private:
    double accumulatedRadiance[3];

  public:
    MaximumRadianceAccumulator();
    ~MaximumRadianceAccumulator() final;
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon) final;
    ColorRgb getAccumulatedRadiance() const;
};

#endif
