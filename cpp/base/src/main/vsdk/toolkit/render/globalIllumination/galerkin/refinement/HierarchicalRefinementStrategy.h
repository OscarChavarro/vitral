#ifndef __HIERARCHICAL_REFINEMENT_STRATEGY__
#define __HIERARCHICAL_REFINEMENT_STRATEGY__

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorkspace.h"

class ClusterTransportPlan;
class ElementSamples;

/**
Shaft culling stuff for hierarchical refinement
*/
class HierarchicalRefinementStrategy {
  private:
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void prepareRefinementIterationState(GalerkinState *galerkinStateRef);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`: valid during the call;
    /// never deleted here.
    static void
    hierarchicRefinementCull(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        bool isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierarchicRefinementUnCull(
        const GalerkinCandidateList **candidatesListRef,
        const GalerkinState *galerkinStateRef);

    static double
    hierarchicRefinementColorToError(ColorRgb radiance);

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static double
    hierarchicRefinementLinkErrorThreshold(
        const Interaction *interactionRef,
        double receiverArea,
        const GalerkinState *galerkinStateRef);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static double
    hierarchicRefinementApproximationError(
        Interaction *interactionRef,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static double
    sourceClusterRadianceVariationError(
        Interaction *interactionRef,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static InteractionEvaluationCode
    hierarchicRefinementEvaluateInteraction(
        Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierarchicRefinementComputeLightTransport(
        Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the hierarchy of its patch or
    /// cluster, kept in the new link; deleted with the hierarchy.
    static int
    hierarchicRefinementCreateSubdivisionLink(
        const GalerkinCandidateList *candidatesListRef,
        GalerkinElement *receiverElementRef,
        GalerkinElement *sourceElementRef,
        Interaction *interactionRef,
        const GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call; never
    /// deleted here.
    static void
    hierarchicRefinementStoreInteraction(
        Interaction *interactionRef,
        const GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef);

    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    static void regularSubDivide(GalerkinElement *elementRef, RefinementWorkspace *workspaceRef, double epsilon);

    /// BORROW: `candidatesListRef`: kept in attribute `candidatesListRef` (see its owner); never
    /// deleted here.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; deleted with its tree by the solver.
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call; never deleted here.
    static void
    refineOrForkSubInteraction(
        const GalerkinCandidateList *candidatesListRef,
        GalerkinElement *receiverElementRef,
        GalerkinElement *sourceElementRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `receiverElementRef`, `sourceElementRef`, `galerkinStateRef`,
    /// `workspaceRef`: valid during the call; never deleted here.
    static void
    refineSubInteraction(
        const GalerkinCandidateList *candidatesListRef,
        GalerkinElement *receiverElementRef,
        GalerkinElement *sourceElementRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierarchicRefinementRegularSubdivideSource(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        bool isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierarchicRefinementRegularSubdivideReceiver(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        bool isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierarchicRefinementSubdivideSourceCluster(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        bool isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call; never deleted here.
    static void
    hierarchicRefinementSubdivideReceiverCluster(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        bool isClusteredGeometry,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `candidatesListRef`, `galerkinStateRef`, `workspaceRef`: valid during the call;
    /// never deleted here.
    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    static bool
    refineRecursive(
        const GalerkinCandidateList **candidatesListRef,
        Interaction *interactionRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call; never deleted here.
    static bool
    refineInteraction(
        Interaction *interactionRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `parentElementRef`, `galerkinStateRef`, `workspaceRef`: valid during the call; never
    /// deleted here.
    static void
    refineInteractionsRecursive(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        RefinementWorkspace *workspaceRef,
        double epsilon);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static bool parallelRefinementSupported(const GalerkinState *galerkinStateRef);
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static int numberOfRefinementThreads(const GalerkinState *galerkinStateRef);

    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; deleted with
    /// its tree by the solver.
    /// BORROW: `groupsRef`, `itemsRef`: valid during the call; never deleted here.
    static void
    collectRefinementItems(
        const GalerkinElement *parentElementRef,
        java::ArrayList<RefinementGroup> *groupsRef,
        java::ArrayList<Interaction *> *itemsRef);

    /// BORROW: `schedulerRef`, `taskRef`, `recordsRef`, `transportsRef`, `nextElementIdRef`: valid
    /// during the call; never deleted here.
    static bool
    commitRefinementTask(
        const RefinementScheduler *schedulerRef,
        const RefinementTask *taskRef,
        RefinementRecord *recordsRef,
        java::ArrayList<Interaction *> *transportsRef,
        int *nextElementIdRef);

    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    applyLightTransports(
        const java::ArrayList<Interaction *> *transportsRef,
        GalerkinState *galerkinStateRef,
        int numberOfThreads,
        double epsilon);

    template<class F>
    static void runWorkers(int numberOfThreads, const F &body);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static int ownerOf(const GalerkinElement *elementRef, int numberOfThreads);

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back
    /// with `Interaction::release`.
    /// BORROW: `scratchRef`, `planRef`, `samplePoolsRef`, `galerkinStateRef`: valid during the
    /// call; never deleted here.
    static void receiverLightTransport(
        const Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        const ClusterTransportPlan *planRef,
        const java::ArrayList<ElementSamples> *samplePoolsRef,
        GalerkinState *galerkinStateRef,
        double epsilon);
    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`, `samplePoolRef`, `planRef`:
    /// valid during the call; never deleted here.
    static void planClusterTransport(
        const Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        GalerkinState *galerkinStateRef,
        int pool,
        java::ArrayList<ElementSamples> *samplePoolRef,
        ClusterTransportPlan *planRef,
        double epsilon);
    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void applyClusterLightTransports(
        const java::ArrayList<Interaction *> *transportsRef,
        GalerkinState *galerkinStateRef,
        int numberOfThreads,
        double epsilon);
    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void sourceLightTransport(const Interaction *interactionRef, const GalerkinState *galerkinStateRef);

  public:
    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    refineInteractions(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    the refinement and form factors of the interactions are computed by
    GalerkinState::numberOfThreads workers, and what they change (light
    transport, new interactions, element ids, warnings) is then committed in
    the serial order. Configurations whose refinement reads or writes shared
    scratch (non isotropic clustering, shaft culling, multi-resolution
    visibility) are refined serially
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; deleted with
    /// its tree by the solver.
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    refineInteractionsInParallel(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        double epsilon);
};

#endif
