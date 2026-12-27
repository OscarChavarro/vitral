#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

InteractionCounts Interaction::counts;

Interaction::Interaction(): tableRef(nullptr), row(-1) {
}

void
Interaction::setReceiverElement(GalerkinElement *elementRef) {
    tableRef->setReceiver(row, elementRef == nullptr ? -1 : elementRef->getNumber());
}

void
Interaction::setSourceElement(GalerkinElement *elementRef) {
    tableRef->setSource(row, elementRef == nullptr ? -1 : elementRef->getNumber());
}

Interaction *
Interaction::create(
    const GalerkinState *galerkinStateRef,
    GalerkinElement *inReceiverElementRef,
    GalerkinElement *inSourceElementRef,
    const double *inKRef,
    double inDeltaK,
    unsigned char inNumberOfBasisFunctionsOnReceiver,
    unsigned char inNumberOfBasisFunctionsOnSource,
    unsigned char inNumberOfReceiverCubaturePositions,
    unsigned char inVisibility)
{
    /// BORROW: result of `GalerkinState::getLinks`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = galerkinStateRef->getLinks();
    const int size = inNumberOfBasisFunctionsOnReceiver * inNumberOfBasisFunctionsOnSource;
    if ( size > linksRef->getCoefficientsPerLink() ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
    }
    if ( inNumberOfReceiverCubaturePositions > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    /// BORROW: result of `GalerkinLinkTable::allocate`; valid in this function; never deleted here.
    Interaction *newInteractionRef = linksRef->allocate();
    newInteractionRef->setReceiverElement(inReceiverElementRef);
    newInteractionRef->setSourceElement(inSourceElementRef);
    newInteractionRef->setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
    newInteractionRef->setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
    newInteractionRef->setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
    newInteractionRef->setVisibility(inVisibility);
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    double *K_REF = newInteractionRef->getK();
    for ( int i = 0; i < size; i++ ) {
        K_REF[i] = inKRef[i];
    }
    newInteractionRef->setDeltaK(inDeltaK);
    count(newInteractionRef, 1, &counts);
    return newInteractionRef;
}

Interaction *
Interaction::createWork(const GalerkinState *galerkinStateRef) {
    return galerkinStateRef->getLinks()->allocate();
}

void
Interaction::releaseWork(Interaction *interactionRef) {
    interactionRef->tableRef->release(interactionRef);
}

void
Interaction::release(Interaction *interactionRef) {
    interactionRef->tableRef->release(interactionRef);
}

void
Interaction::count(const Interaction *interactionRef, const int change, InteractionCounts *countsRef) {
    countsRef->count(
        interactionRef->getReceiverElement()->isCluster(), interactionRef->getSourceElement()->isCluster(), change);
}

void
Interaction::addCounts(const InteractionCounts &changes) {
    counts.add(changes);
}

void
Interaction::copy(const Interaction *fromRef, Interaction *toRef) {
    if ( fromRef->getNumberOfReceiverCubaturePositions() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "copy", "Not yet implemented for higher order approximations");
    }
    /// BORROW: `tableRef`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = fromRef->tableRef;
    linksRef->setReceiver(toRef->row, linksRef->getReceiver(fromRef->row));
    linksRef->setSource(toRef->row, linksRef->getSource(fromRef->row));
    toRef->setNumberOfBasisFunctionsOnReceiver(fromRef->getNumberOfBasisFunctionsOnReceiver());
    toRef->setNumberOfBasisFunctionsOnSource(fromRef->getNumberOfBasisFunctionsOnSource());
    toRef->setNumberOfReceiverCubaturePositions(fromRef->getNumberOfReceiverCubaturePositions());
    toRef->setVisibility(fromRef->getVisibility());
    const int size = fromRef->getNumberOfBasisFunctionsOnReceiver() * fromRef->getNumberOfBasisFunctionsOnSource();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    const double *fromKRef = fromRef->getK();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    double *toKRef = toRef->getK();
    for ( int i = 0; i < size; i++ ) {
        toKRef[i] = fromKRef[i];
    }
    toRef->setDeltaK(fromRef->getDeltaK());
}

int
Interaction::getNumberOfInteractions() {
    return counts.getTotal();
}

int
Interaction::getNumberOfClusterToClusterInteractions() {
    return counts.getClusterToCluster();
}

int
Interaction::getNumberOfClusterToSurfaceInteractions() {
    return counts.getClusterToSurface();
}

int
Interaction::getNumberOfSurfaceToClusterInteractions() {
    return counts.getSurfaceToCluster();
}

int
Interaction::getNumberOfSurfaceToSurfaceInteractions() {
    return counts.getSurfaceToSurface();
}

Interaction *
Interaction::interactionDuplicate(const Interaction *interactionRef) {
    /// BORROW: result of `GalerkinLinkTable::allocate`; valid in this function; never deleted here.
    Interaction *newInteractionRef = interactionRef->tableRef->allocate();
    copy(interactionRef, newInteractionRef);
    count(newInteractionRef, 1, &counts);
    return newInteractionRef;
}

void
Interaction::interactionDestroy(Interaction *interactionRef) {
    count(interactionRef, -1, &counts);
    interactionRef->tableRef->release(interactionRef);
}
