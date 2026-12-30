#ifndef __GALERKIN_BATCHED_VISIBILITY__
#define __GALERKIN_BATCHED_VISIBILITY__

#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BatchedVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"

/**
The batched visibility query on the CPU: one ray after the other, with the
visibility query of the host of the solve (GalerkinVisibilityQuery) and a
shadow cache for each request.

Workspace: owned by one worker, with its own workspace of the host's query.
*/
class GalerkinBatchedVisibility final : public BatchedVisibilityQuery {
  private:
    /// BORROW: state of the solve; outlives this object; never deleted here.
    const GalerkinState *galerkinStateRef;
    /// OWN: deleted in `GalerkinBatchedVisibility::~GalerkinBatchedVisibility`.
    GalerkinVisibilityWorkspace *workspace;
    RenderRayStatistics statistics;
    const double epsilon;

    // Not copyable: declared, not defined
    GalerkinBatchedVisibility(const GalerkinBatchedVisibility &);
    GalerkinBatchedVisibility &operator=(const GalerkinBatchedVisibility &);

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    GalerkinBatchedVisibility(const GalerkinState *inGalerkinStateRef, double inEpsilon);
    ~GalerkinBatchedVisibility() override;

    /// BORROW: `batchRef`: valid during the call; never deleted here.
    void
    query(VisibilityBatch *batchRef) override;

    /** The rays of the queries of this object */
    const RenderRayStatistics &getStatistics() const;
};

#endif
