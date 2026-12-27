#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/ResidentTransport.h"

// Definition of the constants, needed when they are bound to a reference (C++11)
constexpr int QueuedRefinement::PAIRS_PER_GROUP;
constexpr long int QueuedRefinement::CANDIDATES_PER_BLOCK;
constexpr long int QueuedRefinement::ELEMENTS_PER_BLOCK;

QueuedRefinement::QueuedRefinement(
    GalerkinState *inGalerkinStateRef,
    RefinementThreads *inThreadsRef,
    const java::ArrayList<RefinementWorker *> *inWorkersRef,
    const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    epsilon(inEpsilon),
    threadsRef(inThreadsRef),
    evaluatorRef(inGalerkinStateRef->getLinkEvaluator()),
    workersRef(inWorkersRef)
{
}

bool
QueuedRefinement::isResident() const {
    return galerkinStateRef->getResidentTransport() != nullptr && galerkinStateRef->getResidentTransport()->isResident();
}

void
QueuedRefinement::writeRadiance(const int number) {
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *elementRef = galerkinStateRef->getElements()->getElement(number);
    if ( elementRef == nullptr ) {
        return; // Released: no link names it
    }
    if ( elementRef->isCluster() ) {
        const ClusterMaximumRadiance &maximumRadiance = galerkinStateRef->getClusterMaximumRadiance();
        ColorRgb radiance[2];
        radiance[0] = maximumRadiance.contains(elementRef->getNode())
            ? maximumRadiance.get(elementRef->getNode())
            : ClusterTraversalStrategy::maxRadiance(elementRef, galerkinStateRef, epsilon);
        radiance[1] = elementRef->getRadiance()[0];
        evaluatorRef->setRadiance(number, 2, radiance);
    } else {
        const int coefficients = galerkinStateRef->getElements()->getCoefficientsPerElement();
        evaluatorRef->setRadiance(number, coefficients, elementRef->getRadiance());
    }
}

void
QueuedRefinement::start() {
    const bool isRadianceGiven = !isResident();
    evaluatorRef->start(LinkEvaluatorSettings(galerkinStateRef, epsilon), isRadianceGiven);
    const int size = isRadianceGiven ? evaluatorRef->getNumberOfElements() : 0;
    threadsRef->forBlocks(size, ELEMENTS_PER_BLOCK, [&](int /*w*/, long int first, long int end) {
        for ( long int i = first; i < end; i++ ) {
            writeRadiance(static_cast<int>(i));
        }
    });
    evaluatorRef->commitElements();
}

void
QueuedRefinement::addNewElements() {
    const int first = evaluatorRef->getNumberOfElements();
    const int end = galerkinStateRef->getElements()->size();
    if ( first == end ) {
        return;
    }
    evaluatorRef->addElements(end);
    const bool isRadianceGiven = !isResident();
    threadsRef->forBlocks(end - first, ELEMENTS_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            const int number = first + static_cast<int>(i);
            /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never
            /// deleted here.
            const GalerkinElement *elementRef = galerkinStateRef->getElements()->getElement(number);
            if ( elementRef != nullptr ) {
                evaluatorRef->setElement(number, LinkEvaluatorElement(elementRef, galerkinStateRef));
                if ( isRadianceGiven ) {
                    writeRadiance(number);
                }
            }
        }
    });
    evaluatorRef->commitElements();
    if ( galerkinStateRef->getResidentTransport() != nullptr ) {
        galerkinStateRef->getResidentTransport()->addNewElements(epsilon, threadsRef);
    }
}

void
QueuedRefinement::submitGroup(const int slot, const RefinementCandidateTable &candidates, const int first, const int end) {
    evaluatorRef->place(slot, end - first);
    threadsRef->forBlocks(end - first, CANDIDATES_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            const RefinementCandidate &candidate = candidates.get(first + static_cast<int>(i));
            evaluatorRef->setPair(
                slot, static_cast<int>(i), candidate.getReceiver(), candidate.getSource(), candidate.isUnoccluded());
        }
    });
    evaluatorRef->submit(slot);
}

void
QueuedRefinement::completeGroup(const int slot, RefinementCandidateTable *candidatesRef, const int first, const int end) {
    evaluatorRef->wait(slot);
    java::AtomicLong rays(0);
    threadsRef->forBlocks(end - first, CANDIDATES_PER_BLOCK, [&](int w, long int blockFirst, long int blockEnd) {
        long int raysOfBlock = 0;
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            raysOfBlock += workersRef->get(w)->completeCandidate(
                &candidatesRef->get(first + static_cast<int>(i)), *evaluatorRef, slot, static_cast<int>(i));
        }
        rays.addAndGet(raysOfBlock);
    });
    galerkinStateRef->getShadowStatistics()->recordShadowRays(rays.get());
}

void
QueuedRefinement::evaluate(RefinementCandidateTable *candidatesRef, const int first, const int end) {
    int slot = 0;
    int lastFirst = -1;
    for ( int groupFirst = first; groupFirst < end; groupFirst += PAIRS_PER_GROUP ) {
        submitGroup(slot, *candidatesRef, groupFirst, java::Math::min(groupFirst + PAIRS_PER_GROUP, end));
        slot = 1 - slot;
        if ( lastFirst >= 0 ) {
            completeGroup(slot, candidatesRef, lastFirst, groupFirst);
        }
        lastFirst = groupFirst;
    }
    if ( lastFirst >= 0 ) {
        completeGroup(1 - slot, candidatesRef, lastFirst, end);
    }
}
