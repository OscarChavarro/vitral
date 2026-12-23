#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

int Interaction::numberOfInteractions = 0;
int Interaction::numberOfClusterToClusterInteractions = 0;
int Interaction::numberOfClusterToSurfaceInteractions = 0;
int Interaction::numberOfSurfaceToClusterInteractions = 0;
int Interaction::numberOfSurfaceToSurfaceInteractions = 0;

Interaction::Interaction(): table(nullptr), row(-1) {
}

void
Interaction::setReceiverElement(GalerkinElement *element) {
    table->setReceiver(row, element == nullptr ? -1 : element->getNumber());
}

void
Interaction::setSourceElement(GalerkinElement *element) {
    table->setSource(row, element == nullptr ? -1 : element->getNumber());
}

Interaction *
Interaction::create(
    const GalerkinState *galerkinState,
    GalerkinElement *inReceiverElement,
    GalerkinElement *inSourceElement,
    const double *inK,
    double inDeltaK,
    unsigned char inNumberOfBasisFunctionsOnReceiver,
    unsigned char inNumberOfBasisFunctionsOnSource,
    unsigned char inNumberOfReceiverCubaturePositions,
    unsigned char inVisibility)
{
    GalerkinLinkTable *links = galerkinState->getLinks();
    const int size = inNumberOfBasisFunctionsOnReceiver * inNumberOfBasisFunctionsOnSource;
    if ( size > links->getCoefficientsPerLink() ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "create", "More coupling coefficients than the link table holds");
    }
    if ( inNumberOfReceiverCubaturePositions > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = links->allocate();
    newInteraction->setReceiverElement(inReceiverElement);
    newInteraction->setSourceElement(inSourceElement);
    newInteraction->setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
    newInteraction->setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
    newInteraction->setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
    newInteraction->setVisibility(inVisibility);
    double *K = newInteraction->getK();
    for ( int i = 0; i < size; i++ ) {
        K[i] = inK[i];
    }
    newInteraction->setDeltaK(inDeltaK);
    countCreated(newInteraction);
    return newInteraction;
}

Interaction *
Interaction::createWork(const GalerkinState *galerkinState) {
    return galerkinState->getLinks()->allocate();
}

void
Interaction::releaseWork(Interaction *interaction) {
    interaction->table->release(interaction);
}

void
Interaction::release(Interaction *interaction) {
    interaction->table->release(interaction);
}

/**
Adds the interaction to the interaction counters
*/
void
Interaction::countCreated(const Interaction *interaction) {
    numberOfInteractions++;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            numberOfClusterToClusterInteractions++;
        } else {
            numberOfSurfaceToClusterInteractions++;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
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
Interaction::allocateLike(const Interaction *interaction) {
    if ( interaction->getNumberOfReceiverCubaturePositions() > 1 ) {
        Logger::reportMessage("Interaction", Logger::FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    Interaction *newInteraction = interaction->table->allocate();
    GalerkinLinkTable *links = interaction->table;
    links->setReceiver(newInteraction->row, links->getReceiver(interaction->row));
    links->setSource(newInteraction->row, links->getSource(interaction->row));
    newInteraction->setNumberOfBasisFunctionsOnReceiver(interaction->getNumberOfBasisFunctionsOnReceiver());
    newInteraction->setNumberOfBasisFunctionsOnSource(interaction->getNumberOfBasisFunctionsOnSource());
    newInteraction->setNumberOfReceiverCubaturePositions(interaction->getNumberOfReceiverCubaturePositions());
    newInteraction->setVisibility(interaction->getVisibility());
    const int size = interaction->getNumberOfBasisFunctionsOnReceiver() * interaction->getNumberOfBasisFunctionsOnSource();
    const double *K = interaction->getK();
    double *newK = newInteraction->getK();
    for ( int i = 0; i < size; i++ ) {
        newK[i] = K[i];
    }
    newInteraction->setDeltaK(interaction->getDeltaK());
    return newInteraction;
}

/**
Same as interactionDuplicate, but the copy is not counted: for threads that
create interactions which a single thread counts later (countCreated)
*/
Interaction *
Interaction::uncountedDuplicate(const Interaction *interaction) {
    return allocateLike(interaction);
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
Interaction::interactionDuplicate(const Interaction *interaction) {
    Interaction *newInteraction = allocateLike(interaction);
    countCreated(newInteraction);
    return newInteraction;
}

void
Interaction::interactionDestroy(Interaction *interaction) {
    Interaction::numberOfInteractions--;
    if ( interaction->getReceiverElement()->isCluster() ) {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::numberOfClusterToClusterInteractions--;
        } else {
            Interaction::numberOfSurfaceToClusterInteractions--;
        }
    } else {
        if ( interaction->getSourceElement()->isCluster() ) {
            Interaction::numberOfClusterToSurfaceInteractions--;
        } else {
            Interaction::numberOfSurfaceToSurfaceInteractions--;
        }
    }
    interaction->table->release(interaction);
}
