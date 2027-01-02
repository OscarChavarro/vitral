#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWorker.h"

RefinementWorker::RefinementWorker(GalerkinState *inGalerkinStateRef, const double inEpsilon) :
    galerkinStateRef(inGalerkinStateRef),
    epsilon(inEpsilon),
    visibility(inGalerkinStateRef, inEpsilon),
    scratchVisibilityWorkspace(nullptr),
    batch(),
    kernels(),
    kernel(),
    requestOfCandidate(),
    receiverRules(),
    sourceRules(),
    workLinkRef(Interaction::createWork(inGalerkinStateRef)),
    reservedLinks(),
    elementsToSubdivide()
{
    if ( galerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinStateRef->getScratchFrameBufferSize());
    }
}

RefinementWorker::~RefinementWorker() {
    Interaction::releaseWork(workLinkRef);
    galerkinStateRef->getLinks()->release(reservedLinks);
    delete scratchVisibilityWorkspace;
}

java::ArrayList<GalerkinElement *> &
RefinementWorker::getElementsToSubdivide() {
    return elementsToSubdivide;
}

const RenderRayStatistics &
RefinementWorker::getStatistics() const {
    return visibility.getStatistics();
}

Interaction *
RefinementWorker::takeLink() {
    if ( reservedLinks.isEmpty() ) {
        galerkinStateRef->getLinks()->allocate(LINKS_PER_RESERVE, &reservedLinks);
    }
    return reservedLinks.remove(reservedLinks.size() - 1);
}

bool
RefinementWorker::evaluateLink(Interaction *linkRef, RefinementCandidate *candidateRef) {
    const InteractionEvaluationCode code = HierarchicalRefinementStrategy::hierarchicRefinementEvaluateInteraction(
        linkRef, scratchVisibilityWorkspace, galerkinStateRef, epsilon);
    if ( code == InteractionEvaluationCode::ACCURATE_ENOUGH ) {
        return false;
    }

    subdivide(code, linkRef->getReceiverElement(), linkRef->getSourceElement(), candidateRef);
    return true;
}

void
RefinementWorker::refineLink(const Interaction *linkRef, const InteractionEvaluationCode code, RefinementCandidate *candidateRef) {
    subdivide(code, linkRef->getReceiverElement(), linkRef->getSourceElement(), candidateRef);
}

/**
Marks the candidate as subdivided, with the number of its children
*/
void
RefinementWorker::subdivide(
    const InteractionEvaluationCode code,
    GalerkinElement *receiverRef,
    GalerkinElement *sourceRef,
    RefinementCandidate *candidateRef)
{
    int numberOfChildren = 4;
    if ( code == InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER || code == InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE ) {
        /// BORROW: an element of the link; valid in this function; never deleted here.
        GalerkinElement *subdividedRef = code == InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER
            ? receiverRef : sourceRef;
        if ( subdividedRef->getRegularSubElements() == nullptr ) {
            elementsToSubdivide.add(subdividedRef);
        }
    } else {
        const bool dividesReceiver = code == InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER;
        /// BORROW: the subdivided cluster; valid in this function; never deleted here.
        const GalerkinElement *clusterRef = dividesReceiver ? receiverRef : sourceRef;
        /// BORROW: the other element of the link; valid in this function; never deleted here.
        const GalerkinElement *otherRef = dividesReceiver ? sourceRef : receiverRef;
        /// BORROW: result of `GalerkinElement::getIrregularSubElements`; valid in this function;
        /// never deleted here.
        const java::ArrayList<GalerkinElement *> *childrenRef = clusterRef->getIrregularSubElements();
        numberOfChildren = 0;
        for ( long int i = 0; childrenRef != nullptr && i < childrenRef->size(); i++ ) {
            if ( HierarchicalRefinementStrategy::canInteract(childrenRef->get(i), otherRef) ) {
                numberOfChildren++;
            }
        }
    }
    candidateRef->subdivide(code, numberOfChildren);
}

/**
Computes the kernels of a new request of the batch, and asks for the
visibility of the ones that are not 0
@return the number of node pairs too close to interact
*/
int
RefinementWorker::prepareKernels(
    const GalerkinElement *receiverRef,
    const GalerkinElement *sourceRef,
    const VisibilityRequest &request,
    const bool testsOccluders)
{
    int tooClose = 0;
    int pair = request.getFirstPair();
    for ( int r = 0; r < request.getNumberOfReceiverNodes(); r++ ) {
        const Vector3Dd &x = batch.getNode(request.getFirstReceiverNode() + r);
        for ( int s = 0; s < request.getNumberOfSourceNodes(); s++, pair++ ) {
            Vector3Dd direction;
            const double distance = FormFactorStrategy::directionBetweenNodes(
                x, batch.getNode(request.getFirstSourceNode() + s), &direction, epsilon);
            double value = 0.0;
            if ( distance < epsilon ) {
                tooClose++;
            } else {
                value = FormFactorStrategy::unoccludedKernel(direction, distance, receiverRef, sourceRef);
            }
            kernels.add(value);
            if ( testsOccluders && value > 0.0 ) {
                batch.setWanted(pair);
            }
        }
    }
    return tooClose;
}

void
RefinementWorker::prepareBlock(RefinementCandidateTable *candidatesRef, const int first, const int end) {
    /// BORROW: result of `GalerkinState::getElements`; valid in this function; never deleted here.
    const GalerkinElementTable *elementsRef = galerkinStateRef->getElements();
    // Without occluders in the scene, everything is visible
    const bool hasOccluders = galerkinStateRef->getClusterWorld() != nullptr && galerkinStateRef->getClusterWorld()->size() > 0;
    // The candidates of a subdivision follow each other, with one element in common
    int lastReceiver = -1;
    int lastSource = -1;
    int firstReceiverNode = 0;
    int firstSourceNode = 0;
    /// BORROW: cubature rule of the state; valid in this function; never deleted here.
    const CubatureRule *receiverRuleRef = nullptr;
    /// BORROW: cubature rule of the state; valid in this function; never deleted here.
    const CubatureRule *sourceRuleRef = nullptr;

    batch.clear();
    kernels.clear();
    requestOfCandidate.clear();
    receiverRules.clear();
    sourceRules.clear();
    for ( int c = first; c < end; c++ ) {
        RefinementCandidate &candidate = candidatesRef->get(c);
        /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never
        /// deleted here.
        const GalerkinElement *receiverRef = elementsRef->getElement(candidate.getReceiver());
        /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never
        /// deleted here.
        const GalerkinElement *sourceRef = elementsRef->getElement(candidate.getSource());
        if ( FormFactorStrategy::isDegeneratePair(receiverRef, sourceRef) ) {
            requestOfCandidate.add(-1);
            receiverRules.add(nullptr);
            sourceRules.add(nullptr);
            continue;
        }

        Vector3Dd positions[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
        if ( candidate.getReceiver() != lastReceiver ) {
            FormFactorStrategy::determineNodes(receiverRef, GalerkinRole::RECEIVER, galerkinStateRef, &receiverRuleRef, positions);
            firstReceiverNode = batch.getNumberOfNodes();
            for ( int i = 0; i < receiverRuleRef->getNumberOfNodes(); i++ ) {
                batch.addNode(positions[i]);
            }
            lastReceiver = candidate.getReceiver();
        }
        if ( candidate.getSource() != lastSource ) {
            FormFactorStrategy::determineNodes(sourceRef, GalerkinRole::SOURCE, galerkinStateRef, &sourceRuleRef, positions);
            firstSourceNode = batch.getNumberOfNodes();
            for ( int i = 0; i < sourceRuleRef->getNumberOfNodes(); i++ ) {
                batch.addNode(positions[i]);
            }
            lastSource = candidate.getSource();
        }

        VisibilityRequest request(
            firstReceiverNode, receiverRuleRef->getNumberOfNodes(), firstSourceNode, sourceRuleRef->getNumberOfNodes());
        const GalerkinRayExclusions exclusions = FormFactorStrategy::exclusionsOf(receiverRef, sourceRef, galerkinStateRef);
        for ( int i = 0; i < VisibilityRequest::NUMBER_OF_EXCLUDED_FACES; i++ ) {
            request.setExcludedFace(i, exclusions.getExcludedFace(i));
        }
        request.setExcludedInterval(0, exclusions.getExcludedFirstFace1(), exclusions.getExcludedLastFace1());
        request.setExcludedInterval(1, exclusions.getExcludedFirstFace2(), exclusions.getExcludedLastFace2());
        const int index = batch.addRequest(request);
        requestOfCandidate.add(index);
        receiverRules.add(receiverRuleRef);
        sourceRules.add(sourceRuleRef);
        candidate.setNodesTooClose(
            prepareKernels(receiverRef, sourceRef, batch.getRequest(index), hasOccluders && !candidate.isUnoccluded()));
    }
}

/**
Sets the elements and basis sizes of a link. A cluster always has a constant
approximation
*/
void
RefinementWorker::setElements(Interaction *linkRef, GalerkinElement *receiverRef, GalerkinElement *sourceRef) {
    linkRef->setReceiverElement(receiverRef);
    linkRef->setSourceElement(sourceRef);
    linkRef->setNumberOfBasisFunctionsOnReceiver(receiverRef->isCluster() ? 1 : receiverRef->getBasisSize());
    linkRef->setNumberOfBasisFunctionsOnSource(sourceRef->isCluster() ? 1 : sourceRef->getBasisSize());
}

/**
Computes the form factor, error and visibility of the link under construction
@param candidate its position in the block
*/
void
RefinementWorker::completeLink(const int candidate, const bool unoccluded) {
    if ( requestOfCandidate.get(candidate) < 0 ) {
        FormFactorStrategy::setDegenerateFormFactor(workLinkRef);
        return;
    }

    const VisibilityRequest &request = batch.getRequest(requestOfCandidate.get(candidate));
    double maximumKernelValue = 0.0;
    double unoccludedKernelValue = 0.0;
    unsigned visibilityCount = 0;
    int pair = request.getFirstPair();
    for ( int r = 0; r < request.getNumberOfReceiverNodes(); r++ ) {
        for ( int s = 0; s < request.getNumberOfSourceNodes(); s++, pair++ ) {
            const bool visible = !batch.isWanted(pair) || batch.isVisible(pair);
            const double value = visible ? kernels.get(pair) : 0.0;
            kernel[r][s] = value;
            unoccludedKernelValue = java::Math::max(unoccludedKernelValue, kernels.get(pair));
            if ( value > maximumKernelValue ) {
                maximumKernelValue = value;
            }
            if ( java::Math::abs(value) > epsilon ) {
                visibilityCount++;
            }
        }
    }
    FormFactorStrategy::boundPointToAreaFormFactors(
        receiverRules.get(candidate), sourceRules.get(candidate), workLinkRef->getSourceElement()->getArea(), kernel);
    FormFactorStrategy::completeFormFactor(
        workLinkRef,
        receiverRules.get(candidate),
        sourceRules.get(candidate),
        kernel,
        maximumKernelValue,
        visibilityCount,
        !unoccluded,
        galerkinStateRef);
    FormFactorStrategy::keepHiddenCluster(workLinkRef, unoccludedKernelValue);
}

void
RefinementWorker::evaluateBlock(RefinementCandidateTable *candidatesRef, const int first, const int end) {
    /// BORROW: result of `GalerkinState::getElements`; valid in this function; never deleted here.
    const GalerkinElementTable *elementsRef = galerkinStateRef->getElements();
    prepareBlock(candidatesRef, first, end);
    visibility.query(&batch);
    for ( int c = first; c < end; c++ ) {
        RefinementCandidate &candidate = candidatesRef->get(c);
        setElements(workLinkRef, elementsRef->getElement(candidate.getReceiver()), elementsRef->getElement(candidate.getSource()));
        completeLink(c - first, candidate.isUnoccluded());
        if ( workLinkRef->getVisibility() != 0 && !evaluateLink(workLinkRef, &candidate) ) {
            /// ARENA: link of the `GalerkinLinkTable` of the state.
            Interaction *linkRef = takeLink();
            Interaction::copy(workLinkRef, linkRef);
            candidate.accept(linkRef->getRow());
        }
    }
}

int
RefinementWorker::completeCandidate(
    RefinementCandidate *candidateRef,
    const QueuedLinkEvaluator &evaluator,
    const int slot,
    const int pair)
{
    const LinkEvaluation evaluation = evaluator.getEvaluation(slot, pair);
    candidateRef->setNodesTooClose(evaluation.getNodesTooClose());
    if ( evaluation.getVisibility() == 0 ) {
        return evaluation.getShadowRays();
    }
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverRef = galerkinStateRef->getElements()->getElement(candidateRef->getReceiver());
    /// BORROW: result of `GalerkinElementTable::getElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceRef = galerkinStateRef->getElements()->getElement(candidateRef->getSource());
    if ( evaluation.getDecision() != InteractionEvaluationCode::ACCURATE_ENOUGH ) {
        subdivide(evaluation.getDecision(), receiverRef, sourceRef, candidateRef);
        return evaluation.getShadowRays();
    }
    /// ARENA: link of the `GalerkinLinkTable` of the state.
    Interaction *linkRef = takeLink();
    setElements(linkRef, receiverRef, sourceRef);
    evaluator.copyCoefficients(
        slot, pair, linkRef->getNumberOfBasisFunctionsOnReceiver() * linkRef->getNumberOfBasisFunctionsOnSource(), linkRef->getK());
    linkRef->setDeltaK(evaluation.getError());
    linkRef->setNumberOfReceiverCubaturePositions(1);
    linkRef->setVisibility(evaluation.getVisibility());
    candidateRef->accept(linkRef->getRow());
    return evaluation.getShadowRays();
}
