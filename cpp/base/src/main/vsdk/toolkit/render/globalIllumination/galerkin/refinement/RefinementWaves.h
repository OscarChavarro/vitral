#ifndef __REFINEMENT_WAVES__
#define __REFINEMENT_WAVES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidateTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementGroup.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementThreads.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorker.h"

/**
The refinement of a parallel Jacobi iteration, breadth first.

With Jacobi iterations, refinement only reads state frozen during the
iteration (radiance, potential, reflectivity, error thresholds), so the order
in which the pairs of elements are evaluated does not matter. First the oracle
is asked about every link (the roots are the ones to refine). Then each wave
evaluates at once all the pairs that the previous one created: a worker takes
a block of them and asks for all their shadow rays with one query (see
RefinementWorker). Between two waves the elements are subdivided.

With a queued link evaluator in the state (a device), it evaluates the waves
instead of the workers: see QueuedRefinement. When the state has a light
transport too, it also asks the oracle about the links that exist, after the
first iteration: see ResidentTransport.

The result is a forest of candidates, whose depth-first order is the order of
the serial refinement. RefinementCommit follows it to change the lists of
links and the ids of the elements as the serial refinement does.
*/
class RefinementWaves {
  private:
    static constexpr long int ITEMS_PER_BLOCK = 1024;
    static constexpr long int CANDIDATES_PER_BLOCK = 128;
    static constexpr long int EXPANSIONS_PER_BLOCK = 1024;

    /** The roots that a worker found in a block of items: a run of its own list */
    class RootRun {
      private:
        int worker;
        long int first;
        long int end;

      public:
        RootRun() : worker(0), first(0), end(0) {}
        RootRun(int inWorker, long int inFirst, long int inEnd) : worker(inWorker), first(inFirst), end(inEnd) {}
        int getWorker() const { return worker; }
        long int getFirst() const { return first; }
        long int getEnd() const { return end; }
    };

    /// BORROW: state of the solve; outlives this object; never deleted here.
    GalerkinState *galerkinStateRef;
    const double epsilon;
    /// BORROW: threads of the iteration; outlive this object; never deleted here.
    RefinementThreads *threadsRef;
    /// OWN: elements deleted in `RefinementWaves::~RefinementWaves`; null until its worker needs it.
    java::ArrayList<RefinementWorker *> workers;
    RefinementCandidateTable candidates;
    java::ArrayList<long int> itemOfRoot;

    // Not copyable: declared, not defined
    RefinementWaves(const RefinementWaves &);
    RefinementWaves &operator=(const RefinementWaves &);

    /// BORROW (return): element of `workers`; never deleted by the caller.
    RefinementWorker *worker(int index);

    /** Whether the links are to be asked to the light transport of the state, that has them */
    bool isResident() const;

    void evaluateItems(const java::ArrayList<RefinementGroup> &groups);
    void subdivideElements();
    int expand(int first, int end);
    void writeChildren(RefinementCandidate *parentRef, int firstChild);
    void evaluate(int first, int end);
    void makeWorkers();
    void reserveLinks(long int count);

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inThreadsRef`: kept in attribute `threadsRef` (see its owner); never deleted here.
    RefinementWaves(GalerkinState *inGalerkinStateRef, RefinementThreads *inThreadsRef, double inEpsilon);

    /** Adds the shadow rays to the ones of the state */
    ~RefinementWaves();

    /**
    Refines the links of the groups. The new children of the elements have the
    id 0, and the new links are neither counted nor in a list
    */
    void refine(const java::ArrayList<RefinementGroup> &groups);

    /** The first ones are the roots, in the order of the items */
    const RefinementCandidateTable &getCandidates() const;
    int getNumberOfRoots() const;
    long int getItemOfRoot(int root) const;
};

#endif
