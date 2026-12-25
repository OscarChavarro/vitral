#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

int Interaction::numberOfInteractions = 0;
int Interaction::numberOfClusterToClusterInteractions = 0;
int Interaction::numberOfClusterToSurfaceInteractions = 0;
int Interaction::numberOfSurfaceToClusterInteractions = 0;
int Interaction::numberOfSurfaceToSurfaceInteractions = 0;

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
    countCreated(newInteractionRef);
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

/**
Adds the interaction to the interaction counters
*/
void
Interaction::countCreated(const Interaction *interactionRef) {
    numberOfInteractions++;
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            numberOfClusterToClusterInteractions++;
        } else {
            numberOfSurfaceToClusterInteractions++;
        }
    } else {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            numberOfClusterToSurfaceInteractions++;
        } else {
            numberOfSurfaceToSurfaceInteractions++;
        }
    }
}

/**
A new row of the table of the interaction with the same data
*/
Interaction *
Interaction::allocateLike(const Interaction *interactionRef) {
    if ( interactionRef->getNumberOfReceiverCubaturePositions() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    /// BORROW: result of `GalerkinLinkTable::allocate`; valid in this function; never deleted here.
    Interaction *newInteractionRef = interactionRef->tableRef->allocate();
    /// BORROW: `tableRef`; valid in this function; never deleted here.
    GalerkinLinkTable *linksRef = interactionRef->tableRef;
    linksRef->setReceiver(newInteractionRef->row, linksRef->getReceiver(interactionRef->row));
    linksRef->setSource(newInteractionRef->row, linksRef->getSource(interactionRef->row));
    newInteractionRef->setNumberOfBasisFunctionsOnReceiver(interactionRef->getNumberOfBasisFunctionsOnReceiver());
    newInteractionRef->setNumberOfBasisFunctionsOnSource(interactionRef->getNumberOfBasisFunctionsOnSource());
    newInteractionRef->setNumberOfReceiverCubaturePositions(interactionRef->getNumberOfReceiverCubaturePositions());
    newInteractionRef->setVisibility(interactionRef->getVisibility());
    const int size = interactionRef->getNumberOfBasisFunctionsOnReceiver() * interactionRef->getNumberOfBasisFunctionsOnSource();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    const double *K_REF = interactionRef->getK();
    /// BORROW: result of `Interaction::getK`; valid in this function; never deleted here.
    double *newKRef = newInteractionRef->getK();
    for ( int i = 0; i < size; i++ ) {
        newKRef[i] = K_REF[i];
    }
    newInteractionRef->setDeltaK(interactionRef->getDeltaK());
    return newInteractionRef;
}

/**
Same as interactionDuplicate, but the copy is not counted: for threads that
create interactions which a single thread counts later (countCreated)
*/
Interaction *
Interaction::uncountedDuplicate(const Interaction *interactionRef) {
    return allocateLike(interactionRef);
}

int
Interaction::getNumberOfInteractions() {
    return numberOfInteractions;
}

int
Interaction::getNumberOfClusterToClusterInteractions() {
    return numberOfClusterToClusterInteractions;
}

int
Interaction::getNumberOfClusterToSurfaceInteractions() {
    return numberOfClusterToSurfaceInteractions;
}

int
Interaction::getNumberOfSurfaceToClusterInteractions() {
    return numberOfSurfaceToClusterInteractions;
}

int
Interaction::getNumberOfSurfaceToSurfaceInteractions() {
    return numberOfSurfaceToSurfaceInteractions;
}

Interaction *
Interaction::interactionDuplicate(const Interaction *interactionRef) {
    /// BORROW: result of `Interaction::allocateLike`; valid in this function; never deleted here.
    Interaction *newInteractionRef = allocateLike(interactionRef);
    countCreated(newInteractionRef);
    return newInteractionRef;
}

void
Interaction::interactionDestroy(Interaction *interactionRef) {
    Interaction::numberOfInteractions--;
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            Interaction::numberOfClusterToClusterInteractions--;
        } else {
            Interaction::numberOfSurfaceToClusterInteractions--;
        }
    } else {
        if ( interactionRef->getSourceElement()->isCluster() ) {
            Interaction::numberOfClusterToSurfaceInteractions--;
        } else {
            Interaction::numberOfSurfaceToSurfaceInteractions--;
        }
    }
    interactionRef->tableRef->release(interactionRef);
}
