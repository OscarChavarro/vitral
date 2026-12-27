#ifndef __REFINEMENT_WORKER__
#define __REFINEMENT_WORKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/VisibilityBatch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/GalerkinBatchedVisibility.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLinkEvaluator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidateTable.h"

class Interaction;
class ScratchVisibilityWorkspace;

/**
A worker of the refinement in waves (RefinementWaves): evaluates blocks of
candidates, with its own scratch. A block takes three steps:
1. the cubature nodes of its elements and the kernel of its node pairs, without
   visibility,
2. the visibility of the pairs whose kernel is not 0, all in one query, and
3. the form factor, the error and the oracle of each candidate.

It reads only what an iteration does not change, and writes its candidates and
the new links. The elements to subdivide are left in a list.

Workspace: used by one thread at a time.
*/
class RefinementWorker {
  public:
    /** Rows that a worker takes at a time from the link table */
    static constexpr int LINKS_PER_RESERVE = 256;

  private:

    /// BORROW: state of the solve; outlives this worker; never deleted here.
    GalerkinState *galerkinStateRef;
    const double epsilon;
    GalerkinBatchedVisibility visibility;
    /// OWN: deleted in `RefinementWorker::~RefinementWorker`; null unless the clusters are
    /// Z-visibility ones.
    ScratchVisibilityWorkspace *scratchVisibilityWorkspace;
    VisibilityBatch batch;
    java::ArrayList<double> kernels; // Of the pairs of the batch, without visibility
    double kernel[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    java::ArrayList<int> requestOfCandidate; // -1 for a degenerate pair
    /// BORROW: cubature rules of the state; outlive this worker; never deleted here.
    java::ArrayList<const CubatureRule *> receiverRules;
    /// BORROW: cubature rules of the state; outlive this worker; never deleted here.
    java::ArrayList<const CubatureRule *> sourceRules;
    /// ARENA: link of the `GalerkinLinkTable` of the state, for the one under construction; its row
    /// is given back in the destructor.
    Interaction *workLinkRef;
    /// ARENA: links of the `GalerkinLinkTable` of the state, not used yet; their rows are given
    /// back in the destructor.
    java::ArrayList<Interaction *> reservedLinks;
    /// ARENA: elements of the `GalerkinElementTable` of the state.
    java::ArrayList<GalerkinElement *> elementsToSubdivide;

    // Not copyable: declared, not defined
    RefinementWorker(const RefinementWorker &);
    RefinementWorker &operator=(const RefinementWorker &);

    /// ARENA (return): link of the `GalerkinLinkTable` of the state.
    Interaction *takeLink();

    /// BORROW: `linkRef`, `receiverRef`, `sourceRef`: valid during the call; never deleted here.
    static void
    setElements(Interaction *linkRef, GalerkinElement *receiverRef, GalerkinElement *sourceRef);

    /// ARENA: `receiverRef`, `sourceRef`: elements of the `GalerkinElementTable` of the state; the
    /// divided one may go to `elementsToSubdivide`.
    /// BORROW: `candidateRef`: valid during the call; never deleted here.
    void
    subdivide(
        InteractionEvaluationCode code,
        GalerkinElement *receiverRef,
        GalerkinElement *sourceRef,
        RefinementCandidate *candidateRef);

    /// BORROW: `candidatesRef`: valid during the call; never deleted here.
    void
    prepareBlock(RefinementCandidateTable *candidatesRef, int first, int end);

    /// BORROW: `receiverRef`, `sourceRef`: valid during the call; never deleted here.
    int
    prepareKernels(
        const GalerkinElement *receiverRef,
        const GalerkinElement *sourceRef,
        const VisibilityRequest &request,
        bool testsOccluders);

    void
    completeLink(int candidate, bool unoccluded);

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    RefinementWorker(GalerkinState *inGalerkinStateRef, double inEpsilon);
    ~RefinementWorker();

    /**
    Asks the oracle about a link that exists.
    @return true when it is to be refined; then the candidate says how
    */
    /// BORROW: `linkRef`, `candidateRef`: valid during the call; never deleted here.
    bool
    evaluateLink(Interaction *linkRef, RefinementCandidate *candidateRef);

    /** Makes a candidate of a link that the oracle, asked elsewhere, does not accept */
    /// BORROW: `linkRef`, `candidateRef`: valid during the call; never deleted here.
    void
    refineLink(const Interaction *linkRef, InteractionEvaluationCode code, RefinementCandidate *candidateRef);

    /** Evaluates the candidates [first, end) */
    /// BORROW: `candidatesRef`: valid during the call; never deleted here.
    void
    evaluateBlock(RefinementCandidateTable *candidatesRef, int first, int end);

    /**
    Takes the evaluation of the candidate from the group of the slot, where it
    is one of its pairs. It does not use the visibility query of the host.
    @return the shadow rays that it needed
    */
    /// BORROW: `candidateRef`: valid during the call; never deleted here.
    int
    completeCandidate(RefinementCandidate *candidateRef, const QueuedLinkEvaluator &evaluator, int slot, int pair);

    /**
    The surface elements that the evaluated candidates subdivide and that had
    no children, with repetitions
    */
    java::ArrayList<GalerkinElement *> &getElementsToSubdivide();

    const RenderRayStatistics &getStatistics() const;
};

#endif
