/**
Hierarchical refinement
*/

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include <cstdint>
#include <unistd.h>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCommit.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementWaves.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTransportPlan.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ElementSamples.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

void
HierarchicalRefinementStrategy::prepareRefinementIterationState(GalerkinState *galerkinStateRef) {
    const GalerkinRadiometry &radiometry = galerkinStateRef->getRadiometry();
    galerkinStateRef->setRefinementMinimumArea(radiometry.getTotalArea() * galerkinStateRef->getRelMinElemArea());
    galerkinStateRef->setRefinementRadianceErrorThreshold(hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedRadiance())
        * galerkinStateRef->getRelLinkErrorThreshold());
    galerkinStateRef->setRefinementPowerErrorThresholdNumerator(hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedPower())
        * galerkinStateRef->getRelLinkErrorThreshold());
    galerkinStateRef->setRefinementMaxDirectPotential(galerkinStateRef->getDirectPotentials()->getMaximumPotential());
    if ( galerkinStateRef->isJacobi() && galerkinStateRef->getClustered() && galerkinStateRef->getTopCluster() != nullptr ) {
        galerkinStateRef->getClusterMaximumRadiance().compute(galerkinStateRef->getTopCluster());
    }
}

/**
Does shaft-culling between elements in a interaction (if the user asked for it).
Updates the *candidatesList. Returns the old candidate list, so it can be restored
later (using hierarchicRefinementUnCull())
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementCull(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    bool isClusteredGeometry,
    const GalerkinState *galerkinStateRef,
    double epsilon)
{
    if ( *candidatesListRef == nullptr ) {
        return;
    }

    if ( galerkinStateRef->getShaftCullMode() == GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinStateRef->getShaftCullMode() == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING ) {
        Shaft shaft(galerkinStateRef->getFaces(), galerkinStateRef->getGeometries());
        // Keep these temporaries alive during the full culling pass because Shaft
        // stores references used later in cullGeometry/doCulling.
        ShaftPolygon rcvPolygon;
        ShaftPolygon srcPolygon;
        AxisAlignedBoundingBox srcBounds = AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox rcvBounds = AxisAlignedBoundingBox::empty();

        if ( galerkinStateRef->getExactVisibility()
          && !interactionRef->getReceiverElement()->isCluster()
          && !interactionRef->getSourceElement()->isCluster() ) {
            interactionRef->getReceiverElement()->initPolygon(&rcvPolygon);
            interactionRef->getSourceElement()->initPolygon(&srcPolygon);
            shaft.constructFromPolygonToPolygon(&rcvPolygon, &srcPolygon, epsilon);
        } else {
            shaft.constructFromBoundingBoxes(
                    interactionRef->getReceiverElement()->bounds(&rcvBounds),
                    interactionRef->getSourceElement()->bounds(&srcBounds),
                    epsilon);
        }

        if ( interactionRef->getReceiverElement()->isCluster() ) {
            shaft.setShaftDontOpen(interactionRef->getReceiverElement()->getNode());
        } else {
            shaft.setShaftOmit(interactionRef->getReceiverElement()->getFaceIndex());
        }

        if ( interactionRef->getSourceElement()->isCluster() ) {
            shaft.setShaftDontOpen(interactionRef->getSourceElement()->getNode());
        } else {
            shaft.setShaftOmit(interactionRef->getSourceElement()->getFaceIndex());
        }

        /// OWN: new list given to the caller as its candidate list; deleted by
        /// `hierarchicRefinementUnCull`.
        GalerkinCandidateList *culled = new GalerkinCandidateList();
        if ( isClusteredGeometry ) {
            shaft.cullNode(galerkinStateRef->getGeometries()->getClusterRoot(), culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        } else {
            shaft.doCulling(*candidatesListRef, culled, galerkinStateRef->getShaftCullStrategy(), epsilon);
        }
        *candidatesListRef = culled;
    }
}

/**
Destroys the current geometryCandidatesList and restores the previous one (passed as
an argument)
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementUnCull(
    const GalerkinCandidateList **candidatesListRef,
    const GalerkinState *galerkinStateRef)
{
    if ( galerkinStateRef->getShaftCullMode() == GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT ||
         galerkinStateRef->getShaftCullMode() == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING ) {
        delete *candidatesListRef;
    }
}

/**
Link error estimation
*/

double
HierarchicalRefinementStrategy::hierarchicRefinementColorToError(ColorRgb radiance) {
    return radiance.maximumComponent();
}

/**
Instead of computing the approximation etc... error in radiance or power
error and comparing with a radiance resp. power threshold after weighting
with importance, we modify the threshold and always compare with the error
in radiance norm as if no importance is used. This enables us to skip
estimation of some error terms if it turns out that they are not necessary
anymore
*/
double
HierarchicalRefinementStrategy::hierarchicRefinementLinkErrorThreshold(
    const Interaction *interactionRef,
    const double receiverArea,
    const GalerkinState *galerkinStateRef) {
    double threshold = 0.0;

    switch ( galerkinStateRef->getErrorNorm() ) {
        case GalerkinErrorNorm::RADIANCE_ERROR:
            threshold = galerkinStateRef->getRefinementRadianceErrorThreshold();
            break;
        case GalerkinErrorNorm::POWER_ERROR:
            threshold = galerkinStateRef->getRefinementPowerErrorThresholdNumerator() / (M_PI * receiverArea);
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementEvaluateInteraction", "Invalid error norm");
    }

    // Weight the error with the potential of the receiver in case of view-potential
    // driven gathering (potential is used in a totally different way in shooting
    // algorithms). It is assumed that the average direct potential is about half
    // of the maximum direct potential. This way, about an equal precision is
    // obtained in the visible parts of the scene if importance is used
    // instead of weighting the error, we weight the threshold with the inverse
    if ( galerkinStateRef->getImportanceDriven() &&
         (galerkinStateRef->isJacobi() ||
          galerkinStateRef->getGalerkinIterationMethod() == GalerkinIterationMethod::GAUSS_SEIDEL) ) {
        threshold /= 2.0 * interactionRef->getReceiverElement()->getPotential() / galerkinStateRef->getRefinementMaxDirectPotential();
    }

    return threshold;
}

/**
Compute an estimate for the approximation error that would be made if the
candidate interaction were used for light transport. Use the sources un-shot
radiance when doing shooting and the total radiance when gathering
*/
double
HierarchicalRefinementStrategy::hierarchicRefinementApproximationError(
    Interaction *interactionRef,
    ColorRgb srcRho,
    ColorRgb rcvRho,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    ColorRgb error(0.0, 0.0, 0.0);
    ColorRgb srcRad(0.0, 0.0, 0.0);
    double approxError = 0.0;
    double approxError2;

    switch ( galerkinStateRef->getGalerkinIterationMethod() ) {
        case GalerkinIterationMethod::GAUSS_SEIDEL:
        case GalerkinIterationMethod::JACOBI:
        case GalerkinIterationMethod::PARALLEL_JACOBI:
            if ( interactionRef->getSourceElement()->isCluster()
              && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
                const ClusterMaximumRadiance &maximumRadiance = galerkinStateRef->getClusterMaximumRadiance();
                const int node = interactionRef->getSourceElement()->getNode();
                srcRad = maximumRadiance.contains(node) ? maximumRadiance.get(node)
                    : ClusterTraversalStrategy::maxRadiance(interactionRef->getSourceElement(), galerkinStateRef, epsilon);
            } else {
                srcRad = interactionRef->getSourceElement()->getRadiance()[0];
            }

            error = rcvRho.multiply(interactionRef->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierarchicRefinementColorToError(error);
            break;

        case GalerkinIterationMethod::SOUTH_WELL:
            if ( interactionRef->getSourceElement()->isCluster()
              && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
                // Returns un-shot radiance for shooting
                srcRad = ClusterTraversalStrategy::sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon);
            } else {
                srcRad = interactionRef->getSourceElement()->getUnShotRadiance()[0];
            }

            error = rcvRho.multiply(interactionRef->getDeltaK()).multiply(srcRad);
            error = error.absolute();
            approxError = hierarchicRefinementColorToError(error);

            if ( galerkinStateRef->getImportanceDriven() && interactionRef->getReceiverElement()->isCluster() ) {
                // Make sure the interaction is also suited for transport of un-shot potential
                // from source to receiver. Note that it makes no sense to
                // subdivide receiver patches (potential is only used to help
                // choosing a radiance shooting patch
                approxError2 = (hierarchicRefinementColorToError(srcRho)
                                * interactionRef->getDeltaK() * interactionRef->getSourceElement()->getUnShotPotential());

                // Compare potential error w.r.t. maximum direct potential or importance
                // instead of self-emitted radiance or power
                switch ( galerkinStateRef->getErrorNorm() ) {
                    case GalerkinErrorNorm::RADIANCE_ERROR:
                        approxError2 *= hierarchicRefinementColorToError(
                            galerkinStateRef->getRadiometry().getMaxSelfEmittedRadiance()) / galerkinStateRef->getDirectPotentials()->getMaximumPotential();
                        break;
                    case GalerkinErrorNorm::POWER_ERROR:
                        approxError2 *= hierarchicRefinementColorToError(
                            galerkinStateRef->getRadiometry().getMaxSelfEmittedPower()) / M_PI / galerkinStateRef->getDirectPotentials()->getMaximumImportance();
                        break;
                }
                if ( approxError2 > approxError ) {
                    approxError = approxError2;
                }
            }
            break;

        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementApproximationError", "Invalid iteration method");
    }

    return approxError;
}

/**
Estimates the error due to the variation of the source cluster radiance
as seen from a number of sample positions on the receiver element. Especially
when intra source cluster visibility is handled with a Z-buffer algorithm,
this operation is quite expensive and should be avoided when not strictly
necessary
*/
double
HierarchicalRefinementStrategy::sourceClusterRadianceVariationError(
    Interaction *interactionRef,
    ColorRgb rcvRho,
    double receiverArea,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    double K = interactionRef->getK()[0];
    if ( K == 0.0 || rcvRho.isBlack() || interactionRef->getSourceElement()->getRadiance()[0].isBlack() ) {
        // Receiver reflectivity or coupling coefficient or source radiance is zero
        return 0.0;
    }

    Vector3Dd rcVertices[8];
    int numberOfRcVertices = interactionRef->getReceiverElement()->vertices(rcVertices);

    ColorRgb minimumSrcRad(0.0, 0.0, 0.0);
    ColorRgb maximumSrcRad(0.0, 0.0, 0.0);
    ColorRgb error(0.0, 0.0, 0.0);

    minimumSrcRad = ColorRgb(java::Double::MAX_VALUE, java::Double::MAX_VALUE, java::Double::MAX_VALUE);
    maximumSrcRad = ColorRgb(-java::Double::MAX_VALUE, -java::Double::MAX_VALUE, -java::Double::MAX_VALUE);
    for ( int i = 0; i < numberOfRcVertices; i++ ) {
        ColorRgb rad(0.0, 0.0, 0.0);
        rad = ClusterTraversalStrategy::clusterRadianceToSamplePoint(
                interactionRef->getSourceElement(), rcVertices[i], scratchRef, galerkinStateRef, epsilon);
        minimumSrcRad = minimumSrcRad.minimum(rad);
        maximumSrcRad = maximumSrcRad.maximum(rad);
    }
    error = maximumSrcRad.subtract(minimumSrcRad);

    error = rcvRho.multiply(static_cast<double>(K / receiverArea)).multiply(error);
    error = error.absolute();
    return hierarchicRefinementColorToError(error);
}

InteractionEvaluationCode
HierarchicalRefinementStrategy::hierarchicRefinementEvaluateInteraction(
    Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    ColorRgb srcRho(0.0, 0.0, 0.0);
    ColorRgb rcvRho(0.0, 0.0, 0.0);
    double error;
    double threshold;
    double receiveArea;
    double minimumArea;
    InteractionEvaluationCode code;

    if ( !galerkinStateRef->isHierarchical() ) {
        // Simply don't refine
        return InteractionEvaluationCode::ACCURATE_ENOUGH;
    }

    // Determine receiver area (projected visible area for a receiver cluster)
    // and reflectivity
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        rcvRho = ColorRgb(1.0, 1.0, 1.0);
        receiveArea = ClusterTraversalStrategy::receiverArea(interactionRef, scratchRef, galerkinStateRef, epsilon);
    } else {
        rcvRho = interactionRef->getReceiverElement()->getGalerkinState()->topLevelElement(interactionRef->getReceiverElement()->getFaceIndex())->getRd();
        receiveArea = interactionRef->getReceiverElement()->getArea();
    }

    // Determine source reflectivity
    if ( interactionRef->getSourceElement()->isCluster() ) {
        srcRho = ColorRgb(1.0, 1.0, 1.0);
    } else {
        srcRho = interactionRef->getSourceElement()->getGalerkinState()->topLevelElement(interactionRef->getSourceElement()->getFaceIndex())->getRd();
    }

    // Determine error estimate and error threshold
    threshold = hierarchicRefinementLinkErrorThreshold(interactionRef, receiveArea, galerkinStateRef);
    error = hierarchicRefinementApproximationError(interactionRef, srcRho, rcvRho, scratchRef, galerkinStateRef, epsilon);

    if ( interactionRef->getSourceElement()->isCluster()
         && error < threshold
         && galerkinStateRef->getClusteringStrategy() != GalerkinClusteringStrategy::ISOTROPIC ) {
        error += sourceClusterRadianceVariationError(interactionRef, rcvRho, receiveArea, scratchRef, galerkinStateRef, epsilon);
    }

    // Minimal element area for which subdivision is allowed
    minimumArea = galerkinStateRef->getRefinementMinimumArea();

    code = InteractionEvaluationCode::ACCURATE_ENOUGH;
    if ( error > threshold ) {
        // A very simple but robust subdivision strategy: subdivide the
        // largest of the two elements in order to reduce the error
        if ( (!(interactionRef->getSourceElement()->isCluster()
            && (interactionRef->getSourceElement()->getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)) )
            && (receiveArea > interactionRef->getSourceElement()->getArea()) ) {
            if ( receiveArea > minimumArea ) {
                if ( interactionRef->getReceiverElement()->isCluster() ) {
                    code = InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER;
                } else {
                    code = InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER;
                }
            }
        } else {
            if ( interactionRef->getSourceElement()->isCluster() ) {
                code = InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER;
            } else if ( interactionRef->getSourceElement()->getArea() > minimumArea ) {
                code = InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE;
            }
        }
    }

    return code;
}

/**
Light transport computation
Computes light transport over the given interaction, which is supposed to be
accurate enough for doing so. Renormalisation and reflection and such is done
once for all accumulated received radiance during push-pull
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementComputeLightTransport(
    Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    receiverLightTransport(interactionRef, scratchRef, nullptr, nullptr, galerkinStateRef, epsilon);
    sourceLightTransport(interactionRef, galerkinStateRef);
}

/**
The part of light transport that writes the receiver: the number of
effectively used radiance coefficients and the received radiance. It reads
only the source radiance (frozen during gathering). What the plan, when given,
holds is used instead of computing it (see planClusterTransport)
*/
void
HierarchicalRefinementStrategy::receiverLightTransport(
    const Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    const ClusterTransportPlan *planRef,
    const java::ArrayList<ElementSamples> *samplePoolsRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    // Update the number of effectively used radiance coefficients on the
    // receiver element
    int a = java::Math::min(interactionRef->getNumberOfBasisFunctionsOnReceiver(), interactionRef->getReceiverElement()->getBasisSize());
    int b = java::Math::min(interactionRef->getNumberOfBasisFunctionsOnSource(), interactionRef->getSourceElement()->getBasisSize());
    if ( a > interactionRef->getReceiverElement()->getBasisUsed() ) {
        interactionRef->getReceiverElement()->setBasisUsed(static_cast<char>(a));
    }

    /// BORROW: result of `GalerkinElement::getRadiance`, result of
    /// `GalerkinElement::getUnShotRadiance`, `linkClusterRad`; valid in this function; never
    /// deleted here.
    ColorRgb *srcRadRef;
    /// BORROW: result of `GalerkinElement::getReceivedRadiance`; valid in this function; never
    /// deleted here.
    ColorRgb *rcvRadRef;
    if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        srcRadRef = interactionRef->getSourceElement()->getUnShotRadiance();
    } else {
        srcRadRef = interactionRef->getSourceElement()->getRadiance();
    }

    ColorRgb linkClusterRad(0.0, 0.0, 0.0);
    if ( interactionRef->getSourceElement()->isCluster() && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
        if ( planRef != nullptr && planRef->hasSourceRadiance() ) {
            linkClusterRad = planRef->getSourceRadiance();
        } else {
            linkClusterRad = ClusterTraversalStrategy::sourceClusterRadiance(const_cast<Interaction *>(interactionRef), scratchRef, galerkinStateRef, epsilon);
        }
        srcRadRef = &linkClusterRad;
    }

    if ( interactionRef->getReceiverElement()->isCluster() && interactionRef->getSourceElement() != interactionRef->getReceiverElement() ) {
        if ( planRef != nullptr && planRef->hasReceiverSamples() ) {
            ClusterTraversalStrategy::gatherRadianceFromSamples(
                const_cast<Interaction *>(interactionRef), srcRadRef, planRef->getPixelArea(),
                ArrayListStorage::data(samplePoolsRef[planRef->getPool()]) + planRef->getFirstSample(), planRef->getNumberOfSamples());
        } else {
            ClusterTraversalStrategy::gatherRadiance(const_cast<Interaction *>(interactionRef), srcRadRef, scratchRef, galerkinStateRef, epsilon);
        }
    } else {
        rcvRadRef = interactionRef->getReceiverElement()->getReceivedRadiance();
        if ( interactionRef->getNumberOfBasisFunctionsOnReceiver() == 1 && interactionRef->getNumberOfBasisFunctionsOnSource() == 1 ) {
            rcvRadRef[0] = rcvRadRef[0].addScaled(interactionRef->getK()[0], srcRadRef[0]);
        } else {
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRadRef[alpha] = rcvRadRef[alpha].addScaled(interactionRef->getK()[alpha * interactionRef->getNumberOfBasisFunctionsOnSource() + beta], srcRadRef[beta]);
                }
            }
        }
    }

    if ( galerkinStateRef->getImportanceDriven() && galerkinStateRef->getGalerkinIterationMethod() == GalerkinIterationMethod::SOUTH_WELL ) {
        double K = interactionRef->getK()[0];
        ColorRgb srcRho(0.0, 0.0, 0.0);
        if ( interactionRef->getSourceElement()->isCluster() ) {
            srcRho = ColorRgb(1.0, 1.0, 1.0);
        } else {
            srcRho = interactionRef->getSourceElement()->getGalerkinState()->topLevelElement(interactionRef->getSourceElement()->getFaceIndex())->getRd();
        }
        /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never
        /// deleted here.
        GalerkinElement *potentialReceiverRef = interactionRef->getReceiverElement();
        potentialReceiverRef->setReceivedPotential(potentialReceiverRef->getReceivedPotential() +
            static_cast<double>(K * hierarchicRefinementColorToError(srcRho) * interactionRef->getSourceElement()->getUnShotPotential()));
    }
}

/**
The part of light transport that writes the source: the number of effectively
used radiance coefficients and, for importance-driven gathering, the received
potential. It reads only the receiver potential (frozen during gathering)
*/
void
HierarchicalRefinementStrategy::sourceLightTransport(
    const Interaction *interactionRef,
    const GalerkinState *galerkinStateRef)
{
    int b = java::Math::min(interactionRef->getNumberOfBasisFunctionsOnSource(), interactionRef->getSourceElement()->getBasisSize());
    if ( b > interactionRef->getSourceElement()->getBasisUsed() ) {
        interactionRef->getSourceElement()->setBasisUsed(static_cast<char>(b));
    }

    if ( galerkinStateRef->getImportanceDriven() ) {
        if ( galerkinStateRef->getGalerkinIterationMethod() == GalerkinIterationMethod::GAUSS_SEIDEL ||
             galerkinStateRef->isJacobi() ) {
            double K = interactionRef->getK()[0];
            ColorRgb rcvRho(0.0, 0.0, 0.0);
            if ( interactionRef->getReceiverElement()->isCluster() ) {
                rcvRho = ColorRgb(1.0, 1.0, 1.0);
            } else {
                rcvRho = interactionRef->getReceiverElement()->getGalerkinState()->topLevelElement(interactionRef->getReceiverElement()->getFaceIndex())->getRd();
            }
            /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never
            /// deleted here.
            GalerkinElement *potentialReceiverRef = interactionRef->getSourceElement();
            potentialReceiverRef->setReceivedPotential(potentialReceiverRef->getReceivedPotential() +
                static_cast<double>(K * hierarchicRefinementColorToError(rcvRho) * interactionRef->getReceiverElement()->getPotential()));
        } else if ( galerkinStateRef->getGalerkinIterationMethod() != GalerkinIterationMethod::SOUTH_WELL ) {
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "hierarchicRefinementComputeLightTransport", "Did you introduce a new iteration method or so??");
        }
    }
}

/**
Refinement procedures
*/

/**
Computes the form factor and error estimation coefficients. If the form factor
is not zero, the data is filled in the INTERACTION pointed to by 'interaction'
and true is returned. If the elements don't interact, false is returned
*/
int
HierarchicalRefinementStrategy::hierarchicRefinementCreateSubdivisionLink(
    const GalerkinCandidateList *candidatesListRef,
    GalerkinElement *receiverElementRef,
    GalerkinElement *sourceElementRef,
    Interaction *interactionRef,
    const GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    interactionRef->setReceiverElement(receiverElementRef);
    interactionRef->setSourceElement(sourceElementRef);

    // Always a constant approximation on cluster elements
    if ( interactionRef->getReceiverElement()->isCluster() ) {
        interactionRef->setNumberOfBasisFunctionsOnReceiver(1);
    } else {
        interactionRef->setNumberOfBasisFunctionsOnReceiver(receiverElementRef->getBasisSize());
    }

    if ( interactionRef->getSourceElement()->isCluster() ) {
        interactionRef->setNumberOfBasisFunctionsOnSource(1);
    } else {
        interactionRef->setNumberOfBasisFunctionsOnSource(sourceElementRef->getBasisSize());
    }

    const bool isSceneGeometry = (candidatesListRef == galerkinStateRef->getSceneWorld());
    const bool isClusteredGeometry = (candidatesListRef == galerkinStateRef->getClusterWorld());
    FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
        workspaceRef->getVisibilityWorkspace(),
        workspaceRef->getFormFactorWorkspace(),
        candidatesListRef,
        isSceneGeometry,
        isClusteredGeometry,
        interactionRef,
        galerkinStateRef,
        epsilon);

    return interactionRef->getVisibility() != 0;
}

/**
Duplicates the INTERACTION data and stores it with the receivers interactions
if doing gathering and with the source for shooting
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementStoreInteraction(
    Interaction *interactionRef,
    const GalerkinState *galerkinStateRef)
{
    /// BORROW: result of `Interaction::interactionDuplicate`; valid in this function; never deleted
    /// here.
    Interaction *newInteractionRef = Interaction::interactionDuplicate(interactionRef);

    if ( galerkinStateRef->getGalerkinIterationMethod() == GalerkinIterationMethod::SOUTH_WELL ) {
        interactionRef->getSourceElement()->addInteraction(newInteractionRef);
    } else {
        interactionRef->getReceiverElement()->addInteraction(newInteractionRef);
    }
}

/**
Whether a child of a cluster can exchange light with the other element of a
link: a surface element does not when it faces away from the other one
*/
bool
HierarchicalRefinementStrategy::canInteract(const GalerkinElement *childRef, const GalerkinElement *otherRef) {
    if ( childRef->isCluster() ) {
        return true;
    }
    const PlanarFace &face = childRef->getFace();
    return otherRef->isCluster()
        ? !otherRef->getClusterBounds().isBehindPlane(face.getNormal(), face.getPlaneConstant())
        : otherRef->getFace().facing(face);
}

/**
Creates the interaction between the receiver and the source (sub-elements of
a refined interaction), refines it and, if it needs no further refinement,
stores it
*/
void
HierarchicalRefinementStrategy::refineSubInteraction(
    const GalerkinCandidateList *candidatesListRef,
    GalerkinElement *receiverElementRef,
    GalerkinElement *sourceElementRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: result of `Interaction::createWork`; valid in this function; never deleted here.
    Interaction *subInteractionRef = Interaction::createWork(galerkinStateRef);

    /// BORROW: parameter `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *candidatesRef = candidatesListRef;
    if ( hierarchicRefinementCreateSubdivisionLink(
            candidatesRef,
            receiverElementRef,
            sourceElementRef,
            subInteractionRef,
            galerkinStateRef,
            workspaceRef,
            epsilon) &&
         !refineRecursive(
            &candidatesRef,
            subInteractionRef,
            galerkinStateRef,
            workspaceRef,
            epsilon) ) {
        hierarchicRefinementStoreInteraction(subInteractionRef, galerkinStateRef);
    }

    Interaction::releaseWork(subInteractionRef);
}

/**
Subdivides the source element, creates sub-interactions and refines. If the
sub-interactions do not need to be refined any further, they are added to
either the sources, either the receivers interaction list, depending on the
iteration method being used. This routine always replaces interaction with
lower level sub-interactions
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementRegularSubdivideSource(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    bool isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    sourceElementRef->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        /// BORROW: element of `getRegularSubElements`; valid in this function; never deleted here.
        GalerkinElement *childRef = static_cast<GalerkinElement *>(sourceElementRef->getRegularSubElements()[i]);
        refineSubInteraction(*candidatesListRef, receiverElementRef, childRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Same, but subdivides the receiver element
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementRegularSubdivideReceiver(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    bool isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    receiverElementRef->regularSubDivide(epsilon);
    for ( int i = 0; i < 4; i++ ) {
        /// BORROW: element of `getRegularSubElements`; valid in this function; never deleted here.
        GalerkinElement *childRef = static_cast<GalerkinElement *>(receiverElementRef->getRegularSubElements()[i]);
        refineSubInteraction(*candidatesListRef, childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Replace the interaction by interactions with the sub-clusters of the source,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementSubdivideSourceCluster(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    bool isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    for ( int i = 0;
          sourceElementRef->getIrregularSubElements() != nullptr && i < sourceElementRef->getIrregularSubElements()->size();
          i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        GalerkinElement *childElementRef = static_cast<GalerkinElement *>(sourceElementRef->getIrregularSubElements()->get(i));
        if ( !canInteract(childElementRef, receiverElementRef) ) {
            continue;
        }
        refineSubInteraction(*candidatesListRef, receiverElementRef, childElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Replace the interaction by interactions with the sub-clusters of the receiver,
which is a cluster
*/
void
HierarchicalRefinementStrategy::hierarchicRefinementSubdivideReceiverCluster(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    bool isClusteredGeometry,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: element of `candidatesListRef`; valid in this function; never deleted here.
    const GalerkinCandidateList *backupRef = *candidatesListRef;
    hierarchicRefinementCull(candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, epsilon);
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = interactionRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = interactionRef->getReceiverElement();

    for ( int i = 0;
          receiverElementRef->getIrregularSubElements() != nullptr && i < receiverElementRef->getIrregularSubElements()->size();
          i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        GalerkinElement *childRef = static_cast<GalerkinElement *>(receiverElementRef->getIrregularSubElements()->get(i));
        if ( !canInteract(childRef, sourceElementRef) ) {
            continue;
        }
        refineSubInteraction(*candidatesListRef, childRef, sourceElementRef, galerkinStateRef, workspaceRef, epsilon);
    }

    hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
    *candidatesListRef = backupRef;
}

/**
Recursively refines the interaction. Returns true if the interaction was
effectively refined, so the specified interaction can be deleted. Returns false
if the interaction was not refined and is to be retained. If the interaction
does not need to be refined, light transport over the interaction is computed
*/
bool
HierarchicalRefinementStrategy::refineRecursive(
    const GalerkinCandidateList **candidatesListRef,
    Interaction *interactionRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    bool refined = false;

    bool isClusteredGeometry = (*candidatesListRef == galerkinStateRef->getClusterWorld());
    switch ( hierarchicRefinementEvaluateInteraction(interactionRef, workspaceRef->getScratchVisibilityWorkspace(), galerkinStateRef, epsilon) ) {
        case InteractionEvaluationCode::ACCURATE_ENOUGH:
            hierarchicRefinementComputeLightTransport(interactionRef, workspaceRef->getScratchVisibilityWorkspace(), galerkinStateRef, epsilon);
            refined = false;
            break;
        case InteractionEvaluationCode::REGULAR_SUBDIVIDE_SOURCE:
            hierarchicRefinementRegularSubdivideSource(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::REGULAR_SUBDIVIDE_RECEIVER:
            hierarchicRefinementRegularSubdivideReceiver(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::SUBDIVIDE_SOURCE_CLUSTER:
            hierarchicRefinementSubdivideSourceCluster(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = true;
            break;
        case InteractionEvaluationCode::SUBDIVIDE_RECEIVER_CLUSTER:
            hierarchicRefinementSubdivideReceiverCluster(
                    candidatesListRef, interactionRef, isClusteredGeometry, galerkinStateRef, workspaceRef, epsilon);
            refined = true;
            break;
        default:
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::FATAL_ERROR, "refineRecursive", "Invalid result from hierarchicRefinementEvaluateInteraction()");
    }

    return refined;
}

/**
Candidate occluder list for a pair of patches, note it is changed inside the methods!
*/
bool
HierarchicalRefinementStrategy::refineInteraction(
    Interaction *interactionRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::getClusterWorld`; valid in this function; never deleted
    /// here.
    const GalerkinCandidateList *candidateOccluderListRef = galerkinStateRef->getClusterWorld();

    if ( galerkinStateRef->getExactVisibility() && interactionRef->getVisibility() == 255 ) {
        candidateOccluderListRef = nullptr;
    }

    // We know for sure that there is full visibility
    return refineRecursive(&candidateOccluderListRef, interactionRef, galerkinStateRef, workspaceRef, epsilon);
}

/**
Refines and computes light transport over all interactions of the given
toplevel element
*/
void
HierarchicalRefinementStrategy::refineInteractionsRecursive(
    const GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    RefinementWorkspace *workspaceRef,
    double epsilon)
{
    // Interactions will only be replaced by lower level interactions. We try refinement
    // beginning at the lowest levels in the hierarchy and working upwards to
    // prevent already refined interactions from being tested for refinement
    // again
    for ( int i = 0;
          parentElementRef->getIrregularSubElements() != nullptr && i < parentElementRef->getIrregularSubElements()->size();
          i++ ) {
        refineInteractionsRecursive(
            static_cast<GalerkinElement *>(parentElementRef->getIrregularSubElements()->get(i)),
            galerkinStateRef,
            workspaceRef,
            epsilon);
    }

    if ( parentElementRef->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            refineInteractionsRecursive(
                static_cast<GalerkinElement *>(parentElementRef->getRegularSubElements()[i]),
                galerkinStateRef,
                workspaceRef,
                epsilon);
        }
    }

    // Iterate over the interactions. Refined interactions are removed with
    // order-preserving in-place compaction to avoid one temporary list per element.
    // Only the interactions present when the loop starts are refined: the links
    // that their refinement stores in this same list (the receiver kept, the
    // source subdivided) already had their light transport when created. The
    // original RenderPark prepends them (InteractionListAdd), out of the
    // iteration's way; this list appends them, so they are kept but not
    // visited, or their light would be transported twice in the iteration
    const int numberOfInteractions = parentElementRef->getNumberOfInteractions();
    int writeIndex = 0;
    for ( int readIndex = 0; readIndex < parentElementRef->getNumberOfInteractions(); readIndex++ ) {
        /// BORROW: result of `GalerkinElement::getInteraction`; valid in this function; never
        /// deleted here.
        Interaction *interactionRef = parentElementRef->getInteraction(readIndex);
        if ( readIndex < numberOfInteractions && refineInteraction(interactionRef, galerkinStateRef, workspaceRef, epsilon) ) {
            Interaction::interactionDestroy(interactionRef);
        } else {
            if ( writeIndex != readIndex ) {
                parentElementRef->setInteraction(writeIndex, interactionRef);
            }
            writeIndex++;
        }
    }
    parentElementRef->truncateInteractions(writeIndex);
}

void
HierarchicalRefinementStrategy::refineInteractions(
    const GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    prepareRefinementIterationState(galerkinStateRef);
    RefinementWorkspace workspace(
        galerkinStateRef->getVisibilityWorkspace(),
        galerkinStateRef->getFormFactorWorkspace(),
        galerkinStateRef->getScratchVisibilityWorkspace());
    refineInteractionsRecursive(parentElementRef, galerkinStateRef, &workspace, epsilon);
    galerkinStateRef->getClusterMaximumRadiance().clear();
}

bool
HierarchicalRefinementStrategy::parallelRefinementSupported(const GalerkinState *galerkinStateRef) {
    return (galerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::ISOTROPIC
            || galerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY)
        && galerkinStateRef->getShaftCullMode() == GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING
        && !galerkinStateRef->getMultiResolutionVisibility();
}

int
HierarchicalRefinementStrategy::numberOfRefinementThreads(const GalerkinState *galerkinStateRef) {
    if ( galerkinStateRef->getGalerkinIterationMethod() != GalerkinIterationMethod::PARALLEL_JACOBI ) {
        return 1;
    }
    int threads = galerkinStateRef->getNumberOfThreads();
    if ( threads <= 0 ) {
        threads = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
    }
    return threads < 1 ? 1 : threads;
}

/**
Runs body(w) for w = 0 .. numberOfThreads - 1, each in its own thread, and
waits for all
*/
template<class F>
void
HierarchicalRefinementStrategy::runWorkers(int numberOfThreads, const F &body) {
    java::ArrayList<java::Runnable *> tasks;
    java::ArrayList<java::Thread *> threads;
    for ( int w = 0; w < numberOfThreads; w++ ) {
        tasks.add(new java::Runnable([&body, w]() { body(w); }));
        threads.add(new java::Thread(tasks.get(w)));
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        threads.get(w)->start();
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        threads.get(w)->join();
        delete threads.get(w);
        delete tasks.get(w);
    }
}

/**
Worker owning the light transport writes of an element
*/
int
HierarchicalRefinementStrategy::ownerOf(const GalerkinElement *elementRef, int numberOfThreads) {
    unsigned long long x = static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(elementRef)) >> 4;
    x *= 0x9E3779B97F4A7C15ULL;
    return static_cast<int>((x >> 32) % static_cast<unsigned long long>(numberOfThreads));
}

/**
Light transport over the interactions, as if done one after the other in
their order. Each element gets its sums in that order: the interactions are
partitioned by the element written (receiver, then in a second pass source),
keeping their order inside each part, and each part goes to one worker.
With a clustering strategy other than isotropic, light transport to a receiver
cluster writes the surface elements in it, which other receivers (the clusters
containing it, or contained in it) write too, so it is done serially, with the
solver's scratch visibility workspace; with Z-visibility, its renderings are
made ahead in parallel (applyClusterLightTransports). Isotropic clusters
without importance do not come here: each element gathers from its own list
(RefinementCommit).
*/
void
HierarchicalRefinementStrategy::applyLightTransports(
    const java::ArrayList<Interaction *> *transportsRef,
    GalerkinState *galerkinStateRef,
    int numberOfThreads,
    double epsilon)
{
    const long int n = transportsRef->size();
    if ( numberOfThreads > 1 && galerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::Z_VISIBILITY ) {
        applyClusterLightTransports(transportsRef, galerkinStateRef, numberOfThreads, epsilon);
        return;
    }
    if ( numberOfThreads <= 1 || n < 4096 || galerkinStateRef->getClusteringStrategy() != GalerkinClusteringStrategy::ISOTROPIC ) {
        for ( long int i = 0; i < n; i++ ) {
            hierarchicRefinementComputeLightTransport(transportsRef->get(i), galerkinStateRef->getScratchVisibilityWorkspace(), galerkinStateRef, epsilon);
        }
        return;
    }

    // parts[slice * W + owner]: indices of the slice's interactions, in order
    const int W = numberOfThreads;
    java::ArrayList<java::ArrayList<int> *> receiverParts;
    java::ArrayList<java::ArrayList<int> *> sourceParts;
    for ( long int i = 0; i < static_cast<long int>(W) * W; i++ ) {
        receiverParts.add(new java::ArrayList<int>());
        sourceParts.add(new java::ArrayList<int>());
    }
    const long int sliceSize = (n + W - 1) / W;
    runWorkers(W, [&](int slice) {
        const long int first = slice * sliceSize;
        const long int end = java::Math::min(first + sliceSize, n);
        for ( long int i = first; i < end; i++ ) {
            /// BORROW: element of `transportsRef`; valid in this function; never deleted here.
            const Interaction *interactionRef = transportsRef->get(i);
            receiverParts.get(static_cast<long int>(slice) * W + ownerOf(interactionRef->getReceiverElement(), W))->add(static_cast<int>(i));
            sourceParts.get(static_cast<long int>(slice) * W + ownerOf(interactionRef->getSourceElement(), W))->add(static_cast<int>(i));
        }
    });
    runWorkers(W, [&](int owner) {
        for ( int slice = 0; slice < W; slice++ ) {
            /// BORROW: element of `receiverParts`; valid in this function; never deleted here.
            const java::ArrayList<int> *partRef = receiverParts.get(static_cast<long int>(slice) * W + owner);
            for ( long int k = 0; k < partRef->size(); k++ ) {
                receiverLightTransport(transportsRef->get(partRef->get(k)), nullptr, nullptr, nullptr, galerkinStateRef, epsilon);
            }
        }
    });
    runWorkers(W, [&](int owner) {
        for ( int slice = 0; slice < W; slice++ ) {
            /// BORROW: element of `sourceParts`; valid in this function; never deleted here.
            const java::ArrayList<int> *partRef = sourceParts.get(static_cast<long int>(slice) * W + owner);
            for ( long int k = 0; k < partRef->size(); k++ ) {
                sourceLightTransport(transportsRef->get(partRef->get(k)), galerkinStateRef);
            }
        }
    });
    for ( long int i = 0; i < receiverParts.size(); i++ ) {
        delete receiverParts.get(i);
        delete sourceParts.get(i);
    }
}

/**
Computes ahead, in the plan, what the light transport over the interaction
takes from the scratch visibility renderer (Z-visibility clustering): the
radiance of a source cluster and the samples of a receiver cluster seen from
outside. It reads only state frozen during the iteration
*/
void
HierarchicalRefinementStrategy::planClusterTransport(
    const Interaction *interactionRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    int pool,
    java::ArrayList<ElementSamples> *samplePoolRef,
    ClusterTransportPlan *planRef,
    double epsilon)
{
    /// BORROW: parameter `interactionRef`; valid in this function; never deleted here.
    Interaction *linkRef = const_cast<Interaction *>(interactionRef);
    if ( interactionRef->getSourceElement() == interactionRef->getReceiverElement() ) {
        return;
    }
    if ( interactionRef->getSourceElement()->isCluster() ) {
        planRef->setSourceRadiance(ClusterTraversalStrategy::sourceClusterRadiance(linkRef, scratchRef, galerkinStateRef, epsilon));
    }
    double pixelArea;
    if ( interactionRef->getReceiverElement()->isCluster()
      && ClusterTraversalStrategy::receiverSamples(linkRef, scratchRef, galerkinStateRef, &pixelArea, epsilon) ) {
        const java::ArrayList<ElementSamples> &visible = scratchRef->getVisibleElements();
        planRef->setReceiverSamples(pixelArea, pool, samplePoolRef->size(), visible.size());
        for ( long int i = 0; i < visible.size(); i++ ) {
            samplePoolRef->add(visible.get(i));
        }
    }
}

/**
Light transport over the interactions with Z-visibility clustering, as if
done one after the other in their order. In batches, the workers first render
what each interaction needs into their own scratch visibility workspaces
(planClusterTransport); then the transport sums are done serially, in order,
from those plans
*/
void
HierarchicalRefinementStrategy::applyClusterLightTransports(
    const java::ArrayList<Interaction *> *transportsRef,
    GalerkinState *galerkinStateRef,
    int numberOfThreads,
    double epsilon)
{
    const long int n = transportsRef->size();
    const long int batchSize = 16384;
    /// OWN: deleted in this function.
    ScratchVisibilityWorkspace **workspaces = new ScratchVisibilityWorkspace *[numberOfThreads];
    // The samples the plans of each worker count; cleared, keeping their
    // storage, from one batch to the next
    /// OWN: deleted in this function.
    java::ArrayList<ElementSamples> *samplePools = new java::ArrayList<ElementSamples>[numberOfThreads];
    for ( int w = 0; w < numberOfThreads; w++ ) {
        workspaces[w] = new ScratchVisibilityWorkspace(galerkinStateRef->getScratchFrameBufferSize());
    }
    for ( long int first = 0; first < n; first += batchSize ) {
        const long int end = java::Math::min(first + batchSize, n);
        /// OWN: deleted in this function.
        ClusterTransportPlan *plans = new ClusterTransportPlan[end - first];
        java::AtomicLong next(first);
        runWorkers(numberOfThreads, [&](int w) {
            samplePools[w].clear();
            for ( long int i = next.getAndAdd(1); i < end; i = next.getAndAdd(1) ) {
                planClusterTransport(transportsRef->get(i), workspaces[w], galerkinStateRef, w, &samplePools[w], &plans[i - first], epsilon);
            }
        });
        for ( long int i = first; i < end; i++ ) {
            receiverLightTransport(
                transportsRef->get(i), galerkinStateRef->getScratchVisibilityWorkspace(), &plans[i - first], samplePools, galerkinStateRef, epsilon);
            sourceLightTransport(transportsRef->get(i), galerkinStateRef);
        }
        delete[] plans;
    }
    for ( int w = 0; w < numberOfThreads; w++ ) {
        delete workspaces[w];
    }
    delete[] workspaces;
    delete[] samplePools;
}

void
HierarchicalRefinementStrategy::refineInteractionsInParallel(
    const GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    if ( !parallelRefinementSupported(galerkinStateRef) ) {
        if ( galerkinStateRef->getIterationNumber() <= 1 ) {
            Logger::reportMessage("HierarchicalRefinementStrategy", Logger::WARNING, "refineInteractionsInParallel",
                "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling "
                "and no multi-resolution visibility: refining serially");
        }
        refineInteractions(parentElementRef, galerkinStateRef, epsilon);
        return;
    }

    prepareRefinementIterationState(galerkinStateRef);
    RefinementThreads threads(numberOfRefinementThreads(galerkinStateRef));
    /// BORROW: result of `GalerkinState::getResidentTransport`; valid in this function; never
    /// deleted here.
    const ResidentTransport *residentRef = galerkinStateRef->getResidentTransport();
    java::ArrayList<RefinementGroup> collected;
    const bool isKept = residentRef != nullptr && !residentRef->isWithoutLinks();
    if ( !isKept ) {
        RefinementGroup::collect(parentElementRef, &collected);
    }
    const java::ArrayList<RefinementGroup> &groups = isKept ? residentRef->getGroups() : collected;
    RefinementWaves waves(galerkinStateRef, &threads, epsilon);
    waves.refine(groups);
    RefinementCommit commit(galerkinStateRef, &threads, &waves, &groups, epsilon);
    commit.commit(parentElementRef);
    galerkinStateRef->getClusterMaximumRadiance().clear();
}
