#ifndef __SCRATCH_RENDERER__
#define __SCRATCH_RENDERER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"

class ScratchRenderer final: public ClusterLeafOperation {
  private:
    Vector3Dd eyePoint;
    /// BORROW: visibility buffer of the caller; valid during the call that makes this object; never
    /// deleted here.
    ScratchVisibilityBuffer &target;

  public:
    ScratchRenderer(Vector3Dd inEyePoint, ScratchVisibilityBuffer &inTarget);
    ~ScratchRenderer() final;
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon) final;
};

#endif
