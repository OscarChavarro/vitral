#ifndef __LINK_EVALUATION__
#define __LINK_EVALUATION__

#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"

/**
What a QueuedLinkEvaluator says about a pair of elements, but for the
coupling coefficients. The decision only has a meaning when the elements see
each other.
*/
class LinkEvaluation final {
  private:
    double error;
    int nodesTooClose;
    int shadowRays;
    unsigned char visibility;
    InteractionEvaluationCode decision;

  public:
    LinkEvaluation(
        const double inError,
        const int inNodesTooClose,
        const int inShadowRays,
        const unsigned char inVisibility,
        const InteractionEvaluationCode inDecision) :
        error(inError),
        nodesTooClose(inNodesTooClose),
        shadowRays(inShadowRays),
        visibility(inVisibility),
        decision(inDecision)
    {
    }

    /** The error estimate of the link: Interaction::getDeltaK */
    double getError() const { return error; }
    /** Pairs of cubature nodes too close to interact */
    int getNodesTooClose() const { return nodesTooClose; }
    /** Shadow rays that the pair needed */
    int getShadowRays() const { return shadowRays; }
    /** From 0, hidden, to 255: Interaction::getVisibility */
    unsigned char getVisibility() const { return visibility; }
    /** The answer of the oracle */
    InteractionEvaluationCode getDecision() const { return decision; }
};

#endif
