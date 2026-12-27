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

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    hierarchicRefinementStoreInteraction(
        Interaction *interactionRef,
        const GalerkinState *galerkinStateRef);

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

    template<class F>
    static void runWorkers(int numberOfThreads, const F &body);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static int ownerOf(const GalerkinElement *elementRef, int numberOfThreads);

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

  public:
    /** The threads of a Jacobi iteration with this state: one, unless it is a parallel one */
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static int numberOfRefinementThreads(const GalerkinState *galerkinStateRef);

    /// BORROW: `childRef`, `otherRef`: valid during the call; never deleted here.
    static bool
    canInteract(const GalerkinElement *childRef, const GalerkinElement *otherRef);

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
    /// BORROW: `scratchRef`, `planRef`, `samplePoolsRef`, `galerkinStateRef`: valid during the
    /// call; never deleted here.
    static void receiverLightTransport(
        const Interaction *interactionRef,
        ScratchVisibilityWorkspace *scratchRef,
        const ClusterTransportPlan *planRef,
        const java::ArrayList<ElementSamples> *samplePoolsRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void sourceLightTransport(const Interaction *interactionRef, const GalerkinState *galerkinStateRef);

    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    applyLightTransports(
        const java::ArrayList<Interaction *> *transportsRef,
        GalerkinState *galerkinStateRef,
        int numberOfThreads,
        double epsilon);

    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    refineInteractions(
        const GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    breadth first and with GalerkinState::numberOfThreads workers: the
    refinement (RefinementWaves) leaves what depends on the serial order
    to a second step (RefinementCommit). Configurations whose refinement
    reads or writes shared scratch (oriented clustering, shaft culling,
    multi-resolution visibility) are refined serially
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
