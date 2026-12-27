#ifndef __QUEUED_REFINEMENT__
#define __QUEUED_REFINEMENT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedLinkEvaluator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidateTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorker.h"

/**
The refinement in waves (RefinementWaves) of an iteration whose pairs are
evaluated by a queued evaluator (a device): it gives it the elements, and the
candidates of a wave in groups. While it computes one group, the threads read
the last one and prepare the next.
*/
class QueuedRefinement {
  private:
    static constexpr int PAIRS_PER_GROUP = 32768;
    static constexpr long int CANDIDATES_PER_BLOCK = 512;
    static constexpr long int ELEMENTS_PER_BLOCK = 256;

    /// BORROW: state of the solve; outlives this object; never deleted here.
    GalerkinState *galerkinStateRef;
    const double epsilon;
    /// BORROW: threads of the iteration; outlive this object; never deleted here.
    RefinementThreads *threadsRef;
    /// BORROW: evaluator of the state; outlives this object; never deleted here.
    QueuedLinkEvaluator *evaluatorRef;
    /// BORROW: workers of the iteration, one for each thread; outlive this object; never deleted
    /// here.
    const java::ArrayList<RefinementWorker *> *workersRef;

    // Not copyable: declared, not defined
    QueuedRefinement(const QueuedRefinement &);
    QueuedRefinement &operator=(const QueuedRefinement &);

    /** Whether the radiance is in the light transport of the state, and not in the host */
    bool isResident() const;
    void writeRadiance(int number);
    void submitGroup(int slot, const RefinementCandidateTable &candidates, int first, int end);

    /// BORROW: `candidatesRef`: valid during the call; never deleted here.
    void completeGroup(int slot, RefinementCandidateTable *candidatesRef, int first, int end);

  public:
    /// BORROW: `inGalerkinStateRef`: with a queued evaluator; kept in attribute `galerkinStateRef`
    /// (see its owner); never deleted here.
    /// BORROW: `inThreadsRef`: kept in attribute `threadsRef` (see its owner); never deleted here.
    /// BORROW: `inWorkersRef`: kept in attribute `workersRef` (see its owner); never deleted here.
    QueuedRefinement(
        GalerkinState *inGalerkinStateRef,
        RefinementThreads *inThreadsRef,
        const java::ArrayList<RefinementWorker *> *inWorkersRef,
        double inEpsilon);

    /** Gives the evaluator the settings and, when the host has it, the radiance of the iteration */
    void start();

    /** Gives the elements that it does not have to it, and to the light transport of the state */
    void addNewElements();

    /** Evaluates the candidates [first, end) */
    /// BORROW: `candidatesRef`: valid during the call; never deleted here.
    void evaluate(RefinementCandidateTable *candidatesRef, int first, int end);
};

#endif
