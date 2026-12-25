#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingClusteredStrategy.h"

GatheringClusteredStrategy::GatheringClusteredStrategy() {
}

GatheringClusteredStrategy::~GatheringClusteredStrategy() {
}

/**
Updates the potential of the element after a change of the camera, and as such
a potential change in directly received potential
*/
void
GatheringClusteredStrategy::updateClusterDirectPotential(GalerkinElement *element, double potential_increment) {
    if ( element->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            GatheringClusteredStrategy::updateClusterDirectPotential(static_cast<GalerkinElement *>(element->getRegularSubElements()[i]), potential_increment);
        }
    }
    element->setDirectPotential(element->getDirectPotential() + (potential_increment));
    element->setPotential(element->getPotential() + (potential_increment));
}

/**
Recomputes the potential of the cluster and its sub-clusters based on the
potential of the contained patches
*/
double
GatheringClusteredStrategy::updatePotential(GalerkinElement *cluster) {
    if ( cluster->getFlags() & GalerkinElementFlags::IS_CLUSTER_MASK ) {
        cluster->setPotential(0.0);
        for ( int i = 0; cluster->getIrregularSubElements() != nullptr && i < cluster->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subCluster = static_cast<GalerkinElement *>(cluster->getIrregularSubElements()->get(i));
            cluster->setPotential(cluster->getPotential() + (subCluster->getArea() * GatheringClusteredStrategy::updatePotential(subCluster)));
        }
        cluster->setPotential(cluster->getPotential() / (cluster->getArea()));
    }
    return cluster->getPotential();
}

/**
Note: clustering should not be turned off during the calculations
*/
bool
GatheringClusteredStrategy::doGatheringIteration(GalerkinState *galerkinState, const bool directPotentialsUpdated, double epsilon) {
    if ( directPotentialsUpdated ) {
        const GalerkinFaceTable *faces = galerkinState->getFaces();
        for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
            const int patch = faces->getFaceInOrder(i);
            GalerkinElement *top = galerkinState->topLevelElement(patch);
            double potentialIncrement = galerkinState->getDirectPotentials()->get(patch) - top->getDirectPotential();
            GatheringClusteredStrategy::updateClusterDirectPotential(top, potentialIncrement);
        }
        GatheringClusteredStrategy::updatePotential(galerkinState->getTopCluster());
    }

    java::System::out.printf("Galerkin (clustered) iteration %i\n", galerkinState->getIterationNumber());

    // Initial linking stage is replaced by the creation of a self-link between
    // the whole scene and itself
    if ( galerkinState->getIterationNumber() <= 1 ) {
        LinkingClusteredStrategy::createInitialLinks(galerkinState->getTopCluster(), GalerkinRole::RECEIVER, galerkinState);
    }

    double userErrorThreshold = galerkinState->getRelLinkErrorThreshold();

    // Refines and computes light transport over the refined links
    if ( galerkinState->getGalerkinIterationMethod() == GalerkinIterationMethod::PARALLEL_JACOBI ) {
        HierarchicalRefinementStrategy::refineInteractionsInParallel(galerkinState->getTopCluster(), galerkinState, epsilon);
    } else {
        HierarchicalRefinementStrategy::refineInteractions(galerkinState->getTopCluster(), galerkinState, epsilon);
    }

    // TODO: This makes galerkinState non const. Check if this can be changed
    galerkinState->setRelLinkErrorThreshold(static_cast<double>(userErrorThreshold));

    // Push received radiance down the hierarchy to the leaf elements, where
    // it is multiplied with the reflectivity and the self-emitted radiance added,
    // and finally pulls back up for a consistent multi-resolution representation
    // of radiance over all levels
    GalerkinBasis::pushPullRadiance(galerkinState->getTopCluster(), galerkinState, epsilon);

    if ( galerkinState->getImportanceDriven() ) {
        GatheringStrategy::pushPullPotential(galerkinState->getTopCluster(), 0.0, galerkinState->getDirectPotentials());
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinState->setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));

    // The radiance of every face may have changed
    galerkinState->setRadianceChanged(true);

    return false; // Never done
}
