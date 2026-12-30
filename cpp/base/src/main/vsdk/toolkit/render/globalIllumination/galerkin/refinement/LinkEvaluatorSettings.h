#ifndef __LINK_EVALUATOR_SETTINGS__
#define __LINK_EVALUATOR_SETTINGS__

#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRule.h"

class GalerkinState;

/**
What a QueuedLinkEvaluator needs to know of an iteration, besides the
elements: the cubature rules with the basis functions at their nodes, and the
numbers of the oracle.
*/
class LinkEvaluatorSettings final {
  public:
    /** The rules, by their index. The one of a cluster serves for both roles */
    enum Rule {
        RECEIVER_TRIANGLE,
        RECEIVER_QUAD,
        SOURCE_TRIANGLE,
        SOURCE_QUAD,
        CLUSTER
    };
    static constexpr int NUMBER_OF_RULES = 5;

  private:
    /// BORROW: state of the solve; outlives this object; never deleted here.
    const GalerkinState *galerkinStateRef;
    double epsilon;

  public:
    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    LinkEvaluatorSettings(const GalerkinState *inGalerkinStateRef, double inEpsilon);

    /// BORROW (return): cubature rule of the state; never deleted by the caller.
    const CubatureRule *getRule(int rule) const;
    /** The most nodes of a receiver, or of a source */
    int getMaximumReceiverNodes() const;
    int getMaximumSourceNodes() const;
    /**
    The basis function `alpha` of the elements that use the rule, at one of its
    nodes. A cluster has only one, the constant 1
    */
    double getBasisFunction(int rule, int alpha, int node) const;
    int getCoefficientsPerElement() const;
    int getCoefficientsPerLink() const;

    /** Smallest distance between two nodes, and margin of the shadow rays */
    double getEpsilon() const;
    /** A radiance is black when its components are smaller */
    double getBlackTolerance() const;
    /** Whether an element hides others at all */
    bool hasOccluders() const;
    bool isVisibilityExact() const;

    /** Whether the threshold is one of power, to divide by pi times the area of the receiver */
    bool isPowerNorm() const;
    double getErrorThreshold() const;
    double getMinimumArea() const;
};

#endif
