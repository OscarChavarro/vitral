#ifndef __QUEUED_LINK_EVALUATOR__
#define __QUEUED_LINK_EVALUATOR__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluation.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/LinkEvaluatorSettings.h"

/**
Computes on its own the links of the refinement of a Jacobi iteration, as a
device does: the visibility of each pair of elements, the coupling
coefficients, the error estimate and the answer of the oracle. In the exact
arithmetic of the host they are the ones of FormFactorStrategy and
HierarchicalRefinementStrategy, with isotropic clusters and no importance.

It has a copy of the elements, by their number in the GalerkinElementTable:
1. `start`, in each iteration: one thread. The radiance of the elements that it
   has is to be given again, with `setRadiance`, and then `commitElements`.
2. `addElements`, when the hierarchy grows: one thread. The new ones are to be
   given with `setElement` and `setRadiance`, and then `commitElements`.
When a QueuedLightTransport keeps the radiance, `setRadiance` is not called.
Between them, the elements are given from any threads at the same time.

The pairs go in groups. While it computes one, the threads prepare the next or
read the last one. A group occupies one of the slots, through these steps:
1. `place`: one thread says how many pairs the group has,
2. `setPair`: each pair once, from any threads at the same time,
3. `submit`: one thread; it does not wait for the evaluations,
4. `wait`: one thread, and
5. `getEvaluation` and `copyCoefficients`, from any threads, until the slot has
   other group.
The elements only change when no slot is submitted and not waited for.
*/
class QueuedLinkEvaluator {
  public:
    static constexpr int NUMBER_OF_SLOTS = 2;

    virtual ~QueuedLinkEvaluator() {}

    /**
    @param isRadianceGiven whether the host has the radiance of the iteration.
    Otherwise the evaluator already has the one of its elements, and will have
    the one of the new ones, from a QueuedLightTransport
    */
    virtual void
    start(const LinkEvaluatorSettings &settings, bool isRadianceGiven) = 0;

    /** @param numberOfElements how many there are now */
    virtual void
    addElements(int numberOfElements) = 0;

    /** How many it has */
    virtual int
    getNumberOfElements() const = 0;

    virtual void
    setElement(int number, const LinkEvaluatorElement &element) = 0;

    /**
    @param radianceRef the `count` coefficients of its radiance or, of a
    cluster, two values: the maximum radiance below it, and its own
    */
    /// BORROW: `radianceRef`: valid during the call; never deleted here.
    virtual void
    setRadiance(int number, int count, const ColorRgb *radianceRef) = 0;

    virtual void
    commitElements() = 0;

    virtual void
    place(int slot, int numberOfPairs) = 0;

    /** @param unoccluded the elements are known to see each other completely */
    virtual void
    setPair(int slot, int pair, int receiver, int source, bool unoccluded) = 0;

    virtual void
    submit(int slot) = 0;

    virtual void
    wait(int slot) = 0;

    virtual LinkEvaluation
    getEvaluation(int slot, int pair) const = 0;

    /** The first `count` coupling coefficients of a pair that sees each other: see Interaction::getK */
    /// BORROW: `coefficientsRef`: valid during the call; never deleted here.
    virtual void
    copyCoefficients(int slot, int pair, int count, double *coefficientsRef) const = 0;
};

#endif
