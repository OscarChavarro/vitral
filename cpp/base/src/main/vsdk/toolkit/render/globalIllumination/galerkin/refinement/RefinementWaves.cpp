#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/QueuedRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWaves.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/ResidentTransport.h"

// Definition of the constants, needed when they are bound to a reference (C++11)
constexpr long int RefinementWaves::ITEMS_PER_BLOCK;
constexpr long int RefinementWaves::CANDIDATES_PER_BLOCK;
constexpr long int RefinementWaves::EXPANSIONS_PER_BLOCK;

RefinementWaves::RefinementWaves(GalerkinState *inGalerkinStateRef, RefinementThreads *inThreadsRef, const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    epsilon(inEpsilon),
    threadsRef(inThreadsRef),
    workers(),
    candidates(),
    itemOfRoot()
{
    for ( int w = 0; w < threadsRef->getNumberOfThreads(); w++ ) {
        workers.add(nullptr);
    }
}

RefinementWaves::~RefinementWaves() {
    for ( long int w = 0; w < workers.size(); w++ ) {
        if ( workers.get(w) != nullptr ) {
            galerkinStateRef->getShadowStatistics()->add(workers.get(w)->getStatistics());
            delete workers.get(w);
        }
    }
}

const RefinementCandidateTable &
RefinementWaves::getCandidates() const {
    return candidates;
}

int
RefinementWaves::getNumberOfRoots() const {
    return static_cast<int>(itemOfRoot.size());
}

long int
RefinementWaves::getItemOfRoot(const int root) const {
    return itemOfRoot.get(root);
}

/**
The scratch of the worker, made by its own thread
*/
RefinementWorker *
RefinementWaves::worker(const int index) {
    if ( workers.get(index) == nullptr ) {
        workers.set(index, new RefinementWorker(galerkinStateRef, epsilon));
    }
    return workers.get(index);
}

bool
RefinementWaves::isResident() const {
    return galerkinStateRef->getResidentTransport() != nullptr && galerkinStateRef->getResidentTransport()->isResident();
}

/**
Makes the roots: the links that the oracle does not accept
*/
void
RefinementWaves::evaluateItems(const java::ArrayList<RefinementGroup> &groups) {
    const long int numberOfItems = RefinementGroup::countItems(groups);
    /// BORROW: result of `GalerkinState::getResidentTransport`; valid in this function; never
    /// deleted here.
    const ResidentTransport *oracleRef = isResident() ? galerkinStateRef->getResidentTransport() : nullptr;
    const int numberOfThreads = threadsRef->getNumberOfThreads();
    java::ArrayList<RootRun> runs;
    for ( long int i = 0; i < numberOfItems; i += ITEMS_PER_BLOCK ) {
        runs.add(RootRun());
    }
    /// OWN: deleted in this function.
    java::ArrayList<RefinementCandidate> *foundRoots = new java::ArrayList<RefinementCandidate>[numberOfThreads];
    /// OWN: deleted in this function.
    java::ArrayList<long int> *foundItems = new java::ArrayList<long int>[numberOfThreads];

    threadsRef->forBlocks(numberOfItems, ITEMS_PER_BLOCK, [&](int w, long int first, long int end) {
        /// BORROW: result of `RefinementWaves::worker`; valid in this function; never deleted here.
        RefinementWorker *workerRef = worker(w);
        const long int firstRoot = foundItems[w].size();
        for ( long int g = RefinementGroup::find(groups, first), i = first; i < end; g++ ) {
            const RefinementGroup &group = groups.get(g);
            for ( ; i < end && i < group.getEndItem(); i++ ) {
                if ( oracleRef != nullptr && oracleRef->getDecision(i) == InteractionEvaluationCode::ACCURATE_ENOUGH ) {
                    continue;
                }
                /// BORROW: result of `GalerkinElement::getInteraction`; valid in this function;
                /// never deleted here.
                Interaction *linkRef = group.getElement()->getInteraction(static_cast<int>(i - group.getFirstItem()));
                RefinementCandidate root;
                // With exact visibility, a link with full visibility has no occluders
                root.start(
                    linkRef->getReceiverElement()->getNumber(),
                    linkRef->getSourceElement()->getNumber(),
                    galerkinStateRef->getExactVisibility() && linkRef->getVisibility() == 255);
                if ( oracleRef != nullptr ) {
                    workerRef->refineLink(linkRef, oracleRef->getDecision(i), &root);
                }
                if ( oracleRef != nullptr || workerRef->evaluateLink(linkRef, &root) ) {
                    foundRoots[w].add(root);
                    foundItems[w].add(i);
                }
            }
        }
        runs.set(first / ITEMS_PER_BLOCK, RootRun(w, firstRoot, foundItems[w].size()));
    });

    for ( long int b = 0; b < runs.size(); b++ ) {
        const RootRun &run = runs.get(b);
        for ( long int i = run.getFirst(); i < run.getEnd(); i++ ) {
            itemOfRoot.add(foundItems[run.getWorker()].get(i));
            candidates.get(candidates.append(1)) = foundRoots[run.getWorker()].get(i);
        }
    }
    delete[] foundRoots;
    delete[] foundItems;
}

/**
Subdivides the elements that the last wave needs. The new children have the
id 0 until the commit
*/
void
RefinementWaves::subdivideElements() {
    for ( long int w = 0; w < workers.size(); w++ ) {
        if ( workers.get(w) == nullptr ) {
            continue;
        }
        java::ArrayList<GalerkinElement *> &elements = workers.get(w)->getElementsToSubdivide();
        for ( long int i = 0; i < elements.size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *elementRef = elements.get(i);
            if ( elementRef->getRegularSubElements() == nullptr ) {
                elementRef->regularSubDivide(epsilon);
                for ( int k = 0; k < 4; k++ ) {
                    elementRef->getRegularSubElements()[k]->setId(0);
                }
            }
        }
        elements.clear();
    }
}

/**
Writes the candidates that the subdivision of the parent creates
*/
void
RefinementWaves::writeChildren(RefinementCandidate *parentRef, const int firstChild) {
    const InteractionEvaluationCode code = parentRef->getSubdivision();
    const bool dividesReceiver = code == InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER
        || code == InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER;
    const int divided = dividesReceiver ? parentRef->getReceiver() : parentRef->getSource();
    const int kept = dividesReceiver ? parentRef->getSource() : parentRef->getReceiver();
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *dividedRef = galerkinStateRef->getElements()->getElement(divided);
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *keptRef = galerkinStateRef->getElements()->getElement(kept);
    const bool regular = !dividedRef->isCluster();
    const long int numberOfElements = regular ? 4
        : (dividedRef->getIrregularSubElements() == nullptr ? 0 : dividedRef->getIrregularSubElements()->size());

    int next = firstChild;
    for ( long int i = 0; i < numberOfElements; i++ ) {
        /// BORROW: child of the element; valid in this function; never deleted here.
        const GalerkinElement *childRef = regular
            ? dividedRef->getRegularSubElements()[i] : dividedRef->getIrregularSubElements()->get(i);
        if ( regular || HierarchicalRefinementStrategy::canInteract(childRef, keptRef) ) {
            const int child = childRef->getNumber();
            candidates.get(next++).start(dividesReceiver ? child : kept, dividesReceiver ? kept : child, parentRef->isUnoccluded());
        }
    }
    parentRef->setFirstChild(firstChild);
}

/**
Appends to the table the children of the candidates [first, end)
@return the end of the new wave, that starts where the table ended
*/
int
RefinementWaves::expand(const int first, const int end) {
    java::ArrayList<long int> firstChildOfBlock;
    for ( long int i = 0; i < end - first; i += EXPANSIONS_PER_BLOCK ) {
        firstChildOfBlock.add(0);
    }
    threadsRef->forBlocks(end - first, EXPANSIONS_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
        long int children = 0;
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            children += candidates.get(first + static_cast<int>(i)).getNumberOfChildren();
        }
        firstChildOfBlock.set(blockFirst / EXPANSIONS_PER_BLOCK, children);
    });
    long int total = 0;
    for ( long int b = 0; b < firstChildOfBlock.size(); b++ ) {
        const long int children = firstChildOfBlock.get(b);
        firstChildOfBlock.set(b, total);
        total += children;
    }
    const int start = candidates.append(total);
    if ( total > 0 ) {
        threadsRef->forBlocks(end - first, EXPANSIONS_PER_BLOCK, [&](int /*w*/, long int blockFirst, long int blockEnd) {
            int next = start + static_cast<int>(firstChildOfBlock.get(blockFirst / EXPANSIONS_PER_BLOCK));
            for ( long int i = blockFirst; i < blockEnd; i++ ) {
                RefinementCandidate &candidate = candidates.get(first + static_cast<int>(i));
                if ( candidate.getOutcome() == RefinementCandidate::SUBDIVIDED ) {
                    writeChildren(&candidate, next);
                    next += candidate.getNumberOfChildren();
                }
            }
        });
    }
    return candidates.size();
}

void
RefinementWaves::evaluate(const int first, const int end) {
    threadsRef->forBlocks(end - first, CANDIDATES_PER_BLOCK, [&](int w, long int blockFirst, long int blockEnd) {
        worker(w)->evaluateBlock(&candidates, first + static_cast<int>(blockFirst), first + static_cast<int>(blockEnd));
    });
}

void
RefinementWaves::makeWorkers() {
    for ( int w = 0; w < workers.size(); w++ ) {
        worker(w);
    }
}

/**
Creates in parallel the storage that the links of a wave may need
*/
void
RefinementWaves::reserveLinks(const long int count) {
    /// BORROW: link table of the state; never deleted here.
    GalerkinLinkTable *linksRef = galerkinStateRef->getLinks();
    const long int reservedByWorkers = workers.size() * static_cast<long int>(RefinementWorker::LINKS_PER_RESERVE);
    const int first = linksRef->getFirstMissingChunk();
    const int end = linksRef->getChunksFor(count + reservedByWorkers);
    threadsRef->forBlocks(end - first, 1, [&](int /*w*/, long int blockFirst, long int blockEnd) {
        for ( long int i = blockFirst; i < blockEnd; i++ ) {
            linksRef->createChunk(first + static_cast<int>(i));
        }
    });
}

void
RefinementWaves::refine(const java::ArrayList<RefinementGroup> &groups) {
    const bool queued = galerkinStateRef->getLinkEvaluator() != nullptr;
    QueuedRefinement queuedRefinement(galerkinStateRef, threadsRef, &workers, epsilon);
    const bool keepsLinks = queued && galerkinStateRef->getResidentTransport() != nullptr;
    if ( keepsLinks ) {
        queuedRefinement.start();
    }
    if ( isResident() ) {
        galerkinStateRef->getResidentTransport()->evaluateLinks();
    }
    evaluateItems(groups);
    int first = 0;
    int end = candidates.size();
    if ( queued && first < end ) {
        makeWorkers();
        if ( !keepsLinks ) {
            queuedRefinement.start();
        }
    }
    while ( first < end ) {
        subdivideElements();
        const int nextEnd = expand(first, end);
        first = end;
        end = nextEnd;
        reserveLinks(end - first);
        if ( queued ) {
            queuedRefinement.addNewElements();
            queuedRefinement.evaluate(&candidates, first, end);
        } else {
            evaluate(first, end);
        }
    }
    if ( keepsLinks ) {
        // (an iteration without waves may be the first one)
        queuedRefinement.addNewElements();
    }
}
