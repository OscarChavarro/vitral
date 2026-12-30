#ifndef __REFINEMENT_CANDIDATE__
#define __REFINEMENT_CANDIDATE__

#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/InteractionEvaluationCode.h"

/**
A pair of elements considered by a parallel Jacobi iteration: a link that
exists when the iteration starts and is to be refined (a root), or a pair that
the subdivision of another candidate creates. Once evaluated, it was
- rejected, because the elements do not see each other,
- accepted: it has a new link, or
- subdivided: it has a run of candidates, its children in the order of the
  serial refinement.

The elements are their numbers in the GalerkinElementTable. The record is
flat, without pointers.
*/
class RefinementCandidate {
  public:
    enum Outcome {
        REJECTED,
        ACCEPTED,
        SUBDIVIDED
    };

  private:
    int receiver;
    int source;
    int resultRow; // Of the new link if accepted, of the first child if subdivided
    int numberOfChildren;
    short nodesTooClose; // Pairs of cubature nodes too close to interact
    char outcome;
    char subdivision; // InteractionEvaluationCode of the subdivided candidate
    bool unoccluded; // The elements are known to see each other completely

  public:
    /** Without values: the storage of a RefinementCandidateTable is not touched until it is used */
    RefinementCandidate() = default;

    inline void start(int inReceiver, int inSource, bool inUnoccluded);
    inline void accept(int linkRow);
    /** The children are given later, with setFirstChild */
    inline void subdivide(InteractionEvaluationCode code, int inNumberOfChildren);
    inline void setFirstChild(int candidate);
    inline void setNodesTooClose(int pairs);

    inline int getReceiver() const;
    inline int getSource() const;
    inline bool isUnoccluded() const;
    inline Outcome getOutcome() const;
    inline InteractionEvaluationCode getSubdivision() const;
    /** @return the row of the new link if it was accepted, or of its first child if it was subdivided */
    inline int getResultRow() const;
    inline int getNumberOfChildren() const;
    inline int getNodesTooClose() const;
};

/** Starts as rejected */
inline void
RefinementCandidate::start(const int inReceiver, const int inSource, const bool inUnoccluded) {
    receiver = inReceiver;
    source = inSource;
    resultRow = 0;
    numberOfChildren = 0;
    nodesTooClose = 0;
    outcome = static_cast<char>(REJECTED);
    subdivision = 0;
    unoccluded = inUnoccluded;
}

inline void
RefinementCandidate::accept(const int linkRow) {
    outcome = static_cast<char>(ACCEPTED);
    resultRow = linkRow;
}

inline void
RefinementCandidate::subdivide(const InteractionEvaluationCode code, const int inNumberOfChildren) {
    outcome = static_cast<char>(SUBDIVIDED);
    subdivision = static_cast<char>(code);
    numberOfChildren = inNumberOfChildren;
}

inline void
RefinementCandidate::setFirstChild(const int candidate) {
    resultRow = candidate;
}

inline void
RefinementCandidate::setNodesTooClose(const int pairs) {
    nodesTooClose = static_cast<short>(pairs);
}

inline int
RefinementCandidate::getReceiver() const {
    return receiver;
}

inline int
RefinementCandidate::getSource() const {
    return source;
}

inline bool
RefinementCandidate::isUnoccluded() const {
    return unoccluded;
}

inline RefinementCandidate::Outcome
RefinementCandidate::getOutcome() const {
    return static_cast<Outcome>(outcome);
}

inline InteractionEvaluationCode
RefinementCandidate::getSubdivision() const {
    return static_cast<InteractionEvaluationCode>(subdivision);
}

inline int
RefinementCandidate::getResultRow() const {
    return resultRow;
}

inline int
RefinementCandidate::getNumberOfChildren() const {
    return numberOfChildren;
}

inline int
RefinementCandidate::getNodesTooClose() const {
    return nodesTooClose;
}

#endif
