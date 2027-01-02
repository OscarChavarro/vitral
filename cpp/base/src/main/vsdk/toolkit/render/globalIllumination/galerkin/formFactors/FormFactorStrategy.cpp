#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"


/**
References:
- [BEKA1996] Ph. Bekaert, Y. D. Willems, "Error Control for Radiosity", Euro-graphics
  Rendering Workshop, Porto, Portugal, June 1996, pp 153 -164.

- [SILL1995b] F. Sillion, "A Unified Hierarchical Algorithm for Global Illumination
  with Scattering Volumes and Object Clusters", IEEE TVCG Vol 1 Nr 3, September 1995
*/

/**
Tests whether the ray intersects a candidate occluder (or, for the world
lists, the scene). Returns -1 if the ray hits nothing. Returns an arbitrary hit
patch if the ray does intersect one or more geometries. Intersections
further away than minimumDistance are ignored.
*/
int
FormFactorStrategy::shadowTestDiscretization(
    Ray *rayRef,
    const GalerkinCandidateList *candidatesRef,
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
    RenderRayStatistics *shadowStatisticsRef,
    ShadowCache *shadowCacheRef,
    double minimumDistance,
    bool isSceneGeometry,
    bool isClusteredGeometry,
    const GalerkinState *galerkinStateRef,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    shadowStatisticsRef->recordShadowRay();
    const GalerkinFaceTable &faces = *galerkinStateRef->getFaces();
    int hit = shadowCacheRef->cacheHit(faces, rayRef, &minimumDistance, exclusions, epsilon);
    if ( hit >= 0 ) {
        shadowStatisticsRef->recordShadowCacheHit();
    } else {
        if ( !isClusteredGeometry && !isSceneGeometry ) {
            hit = GalerkinOccluderTest::candidatesFirstHit(
                faces,
                *galerkinStateRef->getGeometries(),
                candidatesRef,
                rayRef,
                epsilon * minimumDistance,
                &minimumDistance,
                exclusions,
                epsilon);
        } else {
            hit = galerkinStateRef->getVisibility()->anyFrontFaceHit(
                rayRef,
                epsilon * minimumDistance,
                &minimumDistance,
                exclusions,
                visibilityWorkspaceRef);
        }
        if ( hit >= 0 ) {
            shadowCacheRef->addToShadowCache(hit);
        }
    }

    return hit;
}

void
FormFactorStrategy::reportNodesTooClose(const GalerkinElement *receiverElementRef, const GalerkinElement *sourceElementRef) {
    Logger::reportMessage("FormFactorStrategy", Logger::WARNING, "evaluatePointsPairKernel", java::String::format("Nodes too close too each other (receiver id %d, source id %d)", receiverElementRef->getId(), sourceElementRef->getId()));
}

/**
This routine determines the cubature rule to be used on the given element
and computes the positions on the elements patch that correspond to the nodes
of the cubature rule on the element. The role (RECEIVER or SOURCE) is only
relevant for surface elements
*/
void
FormFactorStrategy::determineNodes(
        const GalerkinElement *elementRef,
        const GalerkinRole role,
        const GalerkinState *galerkinStateRef,
        const CubatureRule **crRef,
        Vector3Dd xRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    Matrix2x2 topTransform{};

    if ( elementRef->isCluster() ) {
        *crRef = galerkinStateRef->getClusterRule();

        AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox::empty();
        elementRef->bounds(&boundingBox);

        double dx = boundingBox.extent(0);
        double dy = boundingBox.extent(1);
        double dz = boundingBox.extent(2);

        const double minX = boundingBox.getMin().x();
        const double minY = boundingBox.getMin().y();
        const double minZ = boundingBox.getMin().z();

        for ( int k = 0; k < (*crRef)->getNumberOfNodes(); k++ ) {
            xRef[k] = Vector3Dd(static_cast<double>(minX + (*crRef)->getU(k) * dx), static_cast<double>(minY + (*crRef)->getV(k) * dy), static_cast<double>(minZ + (*crRef)->getT(k) * dz));
        }
    } else {
        // What cubature rule should be used over the element
        switch ( elementRef->getFace().getNumberOfVertices() ) {
            case 3:
                *crRef = role == GalerkinRole::RECEIVER ? galerkinStateRef->getReceiverTriangleCubatureRule() : galerkinStateRef->getSourceTriangleCubatureRule();
                break;
            case 4:
                *crRef = role == GalerkinRole::RECEIVER ? galerkinStateRef->getReceiverQuadCubatureRule() : galerkinStateRef->getSourceQuadCubatureRule();
                break;
            default:
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "determineNodes", "Can only handle triangular and quadrilateral patches");
        }

        // Compute the transform relating positions on the element to positions on
        // the patch to which it belongs
        if ( elementRef->getTransformToParent() != nullptr ) {
            elementRef->topTransform(&topTransform);
        }

        // Compute the positions x[k] corresponding to the nodes of the cubature rule
        // in the unit square or triangle used to parametrise the element
        for ( int k = 0; *crRef != nullptr && k < (*crRef)->getNumberOfNodes(); k++ ) {
            Vector2Dd node;
            node = Vector2Dd(static_cast<double>((*crRef)->getU(k)), static_cast<double>((*crRef)->getV(k)));
            if ( elementRef->getTransformToParent() != nullptr ) {
                node = topTransform.transformPoint(node);
            }
            xRef[k] = elementRef->getFace().uniformPointAt(node.x(), node.y());
        }
    }
}

/**
Computes the unit direction from the node y of the source to the node x of the
receiver, the one that handles one-sided surfaces correctly.
@return the distance between the nodes
*/
double
FormFactorStrategy::directionBetweenNodes(const Vector3Dd &x, const Vector3Dd &y, Vector3Dd *directionRef, double epsilon) {
    const Vector3Dd difference = x.subtract(y);
    const double distance = difference.length();
    *directionRef = difference.multiplyByInverse(distance, epsilon);
    return distance;
}

/**
The radiosity kernel without visibility, for the direction and distance
that directionBetweenNodes gives. It is 0 when the nodes do not face each other.
Equation [BEKA1996](1), without reflectivity term
*/
double
FormFactorStrategy::unoccludedKernel(
    const Vector3Dd &direction,
    double distance,
    const GalerkinElement *receiverElementRef,
    const GalerkinElement *sourceElementRef)
{
    // Emitter factor times scale, see [SILL1995b]
    double cosThetaY;
    if ( sourceElementRef->isCluster() ) {
        cosThetaY = 0.25;
    } else {
        cosThetaY = direction.dotProduct(sourceElementRef->getFace().getNormal());
        if ( cosThetaY <= 0.0 ) {
            // Ray leaves behind the source
            return 0.0;
        }
    }

    // Receiver factor times scale
    double cosThetaX;
    if ( receiverElementRef->isCluster() ) {
        cosThetaX = 0.25;
    } else {
        cosThetaX = -direction.dotProduct(receiverElementRef->getFace().getNormal());
        if ( cosThetaX <= 0.0 ) {
            // Ray hits receiver from the back
            return 0.0;
        }
    }

    return cosThetaX * cosThetaY / (M_PI * distance * distance);
}

/**
Evaluates the radiosity kernel (*not* taking into account the reflectivity of
the receiver) at positions x on the receiverElement and y on
sourceElement. The shadowGeometryList contains potential occluders.
Shadow caching is used to speed up the visibility detection
between x and y. The shadow cache is initialized before doing the first
evaluation of the kernel between each pair of patches. The un-occluded
point-to-point form factor is returned. Visibility is computed and returned
as part of the kernel.
*/
double
FormFactorStrategy::evaluatePointsPairKernel(
    ShadowCache *shadowCacheRef,
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
    FormFactorWorkspace *formFactorWorkspaceRef,
    const Vector3Dd *xRef,
    const Vector3Dd *yRef,
    const GalerkinElement *receiverElementRef,
    const GalerkinElement *sourceElementRef,
    const GalerkinCandidateList *shadowGeometryListRef,
    const bool isSceneGeometry,
    const bool isClusteredGeometry,
    const GalerkinState *galerkinStateRef,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    Vector3Dd direction;
    const double distance = directionBetweenNodes(*xRef, *yRef, &direction, epsilon);

    // Don't allow too nearby nodes to interact
    if ( distance < epsilon ) {
        reportNodesTooClose(receiverElementRef, sourceElementRef);
        return 0.0;
    }

    const double formFactorKernelTerm = unoccludedKernel(direction, distance, receiverElementRef, sourceElementRef);
    if ( formFactorKernelTerm <= 0.0 ) {
        return 0.0;
    }
    Ray ray;
    ray.setOriginAndDirection(*yRef, direction);
    double shortenedDistance = static_cast<double>(distance * (1.0 - epsilon));

    // Determine transmissivity (visibility)
    double visibilityFactor; // Will be 0.0 or 1.0

    if ( !shadowGeometryListRef || shadowGeometryListRef->size() == 0 ) {
        visibilityFactor = 1.0;
    } else if ( !galerkinStateRef->getMultiResolutionVisibility() ) {
        if ( shadowTestDiscretization(
                &ray,
                shadowGeometryListRef,
                visibilityWorkspaceRef,
                formFactorWorkspaceRef->getShadowStatistics(),
                shadowCacheRef,
                shortenedDistance,
                isSceneGeometry,
                isClusteredGeometry,
                galerkinStateRef,
                exclusions,
                epsilon) < 0 ) {
            // No intersection with occluders means no shadow, so full visibility
            visibilityFactor = 1.0;
        } else {
            // If intersection with occluders found, there is shadow, so no visibility
            visibilityFactor = 0.0;
        }
    } else if ( shadowCacheRef->cacheHit(*galerkinStateRef->getFaces(), &ray, &shortenedDistance, exclusions, epsilon) >= 0 ) {
        visibilityFactor = 0.0;
    } else {
        // Case never used if clustering disabled
        double minimumFeatureSize = 2.0
            * static_cast<double>(java::Math::sqrt(galerkinStateRef->getRadiometry().getTotalArea() * galerkinStateRef->getRelMinElemArea() / M_PI));
        visibilityFactor = FormFactorClusteredStrategy::geomListMultiResolutionVisibility(
            shadowGeometryListRef, shadowCacheRef, &ray, shortenedDistance, sourceElementRef->getBlockerSize(), minimumFeatureSize, galerkinStateRef, exclusions, epsilon);
    }

    return formFactorKernelTerm * visibilityFactor;
}

/**
Bounds the point-to-area form factor at every receiver node by 1. The form
factor from a point x_k to the source, G(x_k) = A_s sum_l w_l G(x_k, y_l), is
the fraction of the hemisphere over x_k that the source covers, so it never
exceeds 1: summed over all sources it is at most 1, the bound [BEKA1996]
section 4.1 states after its equation (11). The cubature estimate is the
imprecise numerical integration of [BEKA1996] section 7, and it exceeds it when
nodes of two elements nearly touch (elements meeting at an edge or a corner),
where 1 / (pi r^2) explodes. With elements already at the minimum area the
refinement cannot remove such a link, and a link with G > 1 and its reciprocal
form a feedback loop of gain above 1 that makes the solution diverge (a tiny
element turns into a bright emitter). The kernel values of a receiver node
whose estimate exceeds 1 are scaled by the same factor, so that the node's
estimate is 1 and its shape over the source (the higher order coefficients
and the error estimate) is kept. Legitimate estimates are below 1 and stay
untouched. With nodes on cluster bounding boxes (0.25 cosine terms) the same
bound holds
*/
void
FormFactorStrategy::boundPointToAreaFormFactors(
    const CubatureRule *receiverCubatureRuleRef,
    const CubatureRule *sourceCubatureRuleRef,
    const double sourceArea,
    double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    for ( int k = 0; receiverCubatureRuleRef != nullptr && sourceCubatureRuleRef != nullptr && k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
        double g = 0.0;
        for ( int l = 0; l < sourceCubatureRuleRef->getNumberOfNodes(); l++ ) {
            g += sourceCubatureRuleRef->getWeight(l) * GxyRef[k][l];
        }
        g *= sourceArea;
        if ( g > 1.0 ) {
            const double scale = 1.0 / g;
            for ( int l = 0; l < sourceCubatureRuleRef->getNumberOfNodes(); l++ ) {
                GxyRef[k][l] *= scale;
            }
        }
    }
}

inline void
FormFactorStrategy::computeInteractionFormFactor(
    const CubatureRule *receiverCubatureRuleRef,
    const CubatureRule *sourceCubatureRuleRef,
    const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
    const GalerkinElement *sourceElementRef,
    const GalerkinElement *receiverElementRef,
    const GalerkinBasis *sourceBasisRef,
    const GalerkinBasis *receiverBasisRef,
    const ColorRgb *sourceRadianceRef,
    double *gMinRef,
    double *gMaxRef,
    double deltaRadianceRef[][3],
    Interaction *twoPatchesInteractionRef)
{
    // 1. Determine basis function values \phi_{i,\alpha}(x_k) at sample positions on the
    //    receiver patch for all basis functions \alpha
    double receiverPhi[GalerkinBasis::MAX_BASIS_SIZE][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]{};

    for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
        if ( receiverElementRef->isCluster() ) {
            // Constant approximation on clusters
            if ( twoPatchesInteractionRef->getNumberOfBasisFunctionsOnReceiver() != 1 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on receiver cluster is not possible");
            }
            receiverPhi[0][k] = 1.0;
        } else {
            for ( int alpha = 0; alpha < twoPatchesInteractionRef->getNumberOfBasisFunctionsOnReceiver() && receiverBasisRef != nullptr; alpha++ ) {
                receiverPhi[alpha][k] = receiverBasisRef->getFunction(alpha)(receiverCubatureRuleRef->getU(k), receiverCubatureRuleRef->getV(k));
            }
        }
    }

    // 2. Start with clean deltaRadiance
    double sourcePhi[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]{};

    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        sourcePhi[i] = 0.0;
    }

    // 3. Compute form factor and write it to interaction K
    for ( int beta = 0; beta < twoPatchesInteractionRef->getNumberOfBasisFunctionsOnSource(); beta++ ) {
        // Determine basis function values \phi_{j,\beta}(x_l) at sample positions on the source patch
        if ( sourceElementRef->isCluster() ) {
            if ( beta > 0 ) {
                Logger::reportMessage("FormFactorStrategy", Logger::FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on source cluster is not possible");
            }
            for ( int l = 0; l < sourceCubatureRuleRef->getNumberOfNodes(); l++ ) {
                sourcePhi[l] = 1.0;
            }
        } else {
            for ( int l = 0; l < sourceCubatureRuleRef->getNumberOfNodes() && sourceBasisRef != nullptr; l++ ) {
                sourcePhi[l] = sourceBasisRef->getFunction(beta)(sourceCubatureRuleRef->getU(l), sourceCubatureRuleRef->getV(l));
            }
        }

        double gBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // G_beta[k] = G_{j,\beta}(x_k)
        double deltaBeta[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]; // delta_beta[k] = \delta_{j,\beta}(x_k)

        for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
            // Compute point-to-patch form factors for positions x_k on receiver and
            // basis function \beta on the source
            gBeta[k] = 0.0;
            for ( int l = 0; l < sourceCubatureRuleRef->getNumberOfNodes(); l++ ) {
                gBeta[k] += sourceCubatureRuleRef->getWeight(l) * GxyRef[k][l] * sourcePhi[l];
            }
            gBeta[k] *= sourceElementRef->getArea();

            // First part of error estimate at receiver node x_k
            deltaBeta[k] = -gBeta[k];
        }

        for ( int alpha = 0; alpha < twoPatchesInteractionRef->getNumberOfBasisFunctionsOnReceiver(); alpha++ ) {
            // Compute patch-to-patch form factor for basis function alpha on the
            // receiver and beta on the source
            double gAlphaBeta = 0.0;
            for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
                gAlphaBeta += receiverCubatureRuleRef->getWeight(k) * receiverPhi[alpha][k] * gBeta[k];
            }
            twoPatchesInteractionRef->getK()[alpha * twoPatchesInteractionRef->getNumberOfBasisFunctionsOnSource() + beta] = static_cast<double>(receiverElementRef->getArea() * gAlphaBeta);

            // Second part of error estimate at receiver node x_k
            for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
                deltaBeta[k] += gAlphaBeta * receiverPhi[alpha][k];
            }
        }

        const double source[3] = {sourceRadianceRef[beta].getR(), sourceRadianceRef[beta].getG(), sourceRadianceRef[beta].getB()};
        for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
            const double weight = static_cast<double>(deltaBeta[k]);
            for ( int channel = 0; channel < 3; channel++ ) {
                deltaRadianceRef[k][channel] += weight * source[channel];
            }
        }

        if ( beta == 0 ) {
            // Determine minimum and maximum point-to-patch form factor
            for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
                if ( gBeta[k] < *gMinRef ) {
                    *gMinRef = gBeta[k];
                }
                if ( gBeta[k] > *gMaxRef ) {
                    *gMaxRef = gBeta[k];
                }
            }
        }
    }
}

inline void
FormFactorStrategy::computeInteractionError(
    const CubatureRule *receiverCubatureRuleRef,
    const GalerkinElement *receiverElementRef,
    const double gMin,
    const double gMax,
    const ColorRgb *sourceRadianceRef,
    double deltaRadianceRef[][3],
    Interaction *linkRef)
{
    // Compute error and write it to interaction deltaK
    if ( sourceRadianceRef[0].isBlack() ) {
        // No source radiance: use constant radiance error approximation
        double gav = linkRef->getK()[0] / receiverElementRef->getArea();
        linkRef->setDeltaK(static_cast<double>(gMax - gav));
        if ( gav - gMin > linkRef->getDeltaK() ) {
            linkRef->setDeltaK(static_cast<double>(gav - gMin));
        }
    } else {
        linkRef->setDeltaK(0.0);
        for ( int k = 0; k < receiverCubatureRuleRef->getNumberOfNodes(); k++ ) {
            const ColorRgb difference(deltaRadianceRef[k][0], deltaRadianceRef[k][1], deltaRadianceRef[k][2]);
            const ColorRgb relativeError = difference.divide(sourceRadianceRef[0]);
            double delta = java::Math::abs(relativeError.maximumComponent());
            if ( delta > linkRef->getDeltaK() ) {
                linkRef->setDeltaK(static_cast<double>(delta));
            }
        }
    }
    linkRef->setNumberOfReceiverCubaturePositions(1); // One error estimation coefficient
}

/**
Higher order area to area form factor computation. See [BEKA1996].
*/
void
FormFactorStrategy::doHigherOrderAreaToAreaFormFactor(
    Interaction *twoPatchesInteractionRef,
    const CubatureRule *receiverCubatureRuleRef,
    const CubatureRule *sourceCubatureRuleRef,
    const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
    const GalerkinState *galerkinStateRef)
{
    // 1. Receiver and source basis description
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = twoPatchesInteractionRef->getReceiverElement();
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = twoPatchesInteractionRef->getSourceElement();
    /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
    /// deleted here.
    const GalerkinBasis *receiverBasisRef;
    /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
    /// deleted here.
    const GalerkinBasis *sourceBasisRef;

    if ( receiverElementRef->isCluster() ) {
        // No basis description for clusters: we always use a constant approximation on clusters
        receiverBasisRef = nullptr;
    } else {
        receiverBasisRef = GalerkinBasis::basisForVertexCount(receiverElementRef->getFace().getNumberOfVertices());
    }

    if ( sourceElementRef->isCluster() ) {
        sourceBasisRef = nullptr;
    } else {
        sourceBasisRef = GalerkinBasis::basisForVertexCount(sourceElementRef->getFace().getNumberOfVertices());
    }

    // 2. Compute form factor (sets K)
    /// BORROW: result of `GalerkinElement::getRadiance`, result of
    /// `GalerkinElement::getUnShotRadiance`; valid in this function; never deleted here.
    const ColorRgb *sourceRadianceRef = (galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL) ?
         sourceElementRef->getUnShotRadiance() : sourceElementRef->getRadiance();
    double deltaRadiance[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][3]{}; // See Bekaert & Willems, p159 bottom
    double gMin = KERNEL_BOUND_START;
    double gMax = -KERNEL_BOUND_START;

    computeInteractionFormFactor(
        receiverCubatureRuleRef,
        sourceCubatureRuleRef,
        GxyRef,
        sourceElementRef,
        receiverElementRef,
        sourceBasisRef,
        receiverBasisRef,
        sourceRadianceRef,
        &gMin,
        &gMax,
        deltaRadiance,
        twoPatchesInteractionRef);

    // 3. Compute error (sets deltaK)
    computeInteractionError(
        receiverCubatureRuleRef, // Inputs
        receiverElementRef,
        gMin,
        gMax,
        sourceRadianceRef,
        deltaRadiance,
        twoPatchesInteractionRef);
}

/**
@return true when no form factor is computed for the pair: a cluster and an
element whose boxes overlap, or a surface element and itself
*/
bool
FormFactorStrategy::isDegeneratePair(const GalerkinElement *receiverElementRef, const GalerkinElement *sourceElementRef) {
    if ( receiverElementRef->isCluster() || sourceElementRef->isCluster() ) {
        AxisAlignedBoundingBox sourceBoundingBox = AxisAlignedBoundingBox::empty();
        AxisAlignedBoundingBox receiverBoundingBox = AxisAlignedBoundingBox::empty();
        receiverElementRef->bounds(&receiverBoundingBox);
        sourceElementRef->bounds(&sourceBoundingBox);
        return !receiverBoundingBox.isDisjointFrom(sourceBoundingBox);
    }
    return receiverElementRef == sourceElementRef;
}

/**
Fills the link of a pair for which isDegeneratePair is true
*/
void
FormFactorStrategy::setDegenerateFormFactor(Interaction *linkRef) {
    // Take 0 as form factor
    for ( int i = 0; i < linkRef->getNumberOfBasisFunctionsOnReceiver() * linkRef->getNumberOfBasisFunctionsOnSource(); i++ ) {
        linkRef->getK()[i] = 0.0;
    }
    linkRef->setNumberOfReceiverCubaturePositions(1);
    if ( linkRef->getReceiverElement()->isCluster() || linkRef->getSourceElement()->isCluster() ) {
        // Interactions between a pair of overlapping source and receiver are
        // not allowed: a large error on the form factor, and half visibility
        linkRef->setDeltaK(1.0);
        linkRef->setVisibility(128);
    } else {
        // We assume that no light transport can take place between a surface
        // element and itself: no error, and full occlusion
        linkRef->setDeltaK(0.0);
        linkRef->setVisibility(0);
    }
}

/**
The faces that the rays between the two elements ignore: their faces (and
their twins), in order to avoid immediate self-intersections, and the faces
below a cluster
*/
GalerkinRayExclusions
FormFactorStrategy::exclusionsOf(
    const GalerkinElement *receiverElementRef,
    const GalerkinElement *sourceElementRef,
    const GalerkinState *galerkinStateRef)
{
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = galerkinStateRef->getGeometries();
    const int receiverFace = receiverElementRef->isCluster() ? -1 : receiverElementRef->getFaceIndex();
    const int sourceFace = sourceElementRef->isCluster() ? -1 : sourceElementRef->getFaceIndex();
    const int receiverTwin = receiverFace >= 0 ? facesRef->getTwin(receiverFace) : -1;
    const int sourceTwin = sourceFace >= 0 ? facesRef->getTwin(sourceFace) : -1;
    const int receiverNode = receiverElementRef->isCluster() ? receiverElementRef->getNode() : -1;
    const int sourceNode = sourceElementRef->isCluster() ? sourceElementRef->getNode() : -1;
    const int receiverFirstFace = receiverNode >= 0 ? geometriesRef->getFirstFace(receiverNode) : 0;
    const int receiverLastFace = receiverNode >= 0 ? geometriesRef->getLastFace(receiverNode) : -1;
    const int sourceFirstFace = sourceNode >= 0 ? geometriesRef->getFirstFace(sourceNode) : 0;
    const int sourceLastFace = sourceNode >= 0 ? geometriesRef->getLastFace(sourceNode) : -1;
    return GalerkinRayExclusions(
        receiverFace,
        receiverTwin,
        sourceFace,
        sourceTwin,
        receiverNode,
        receiverFirstFace,
        receiverLastFace,
        sourceNode,
        sourceFirstFace,
        sourceLastFace);
}

/**
Completes a link from the kernel values of its node pairs, with visibility
@param visibilityCount node pairs whose kernel is not 0
@param occludersTested false when the visibility was known beforehand
*/
void
FormFactorStrategy::completeFormFactor(
    Interaction *linkRef,
    const CubatureRule *receiverCubatureRuleRef,
    const CubatureRule *sourceCubatureRuleRef,
    double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
    double maximumKernelValue,
    unsigned visibilityCount,
    bool occludersTested,
    const GalerkinState *galerkinStateRef)
{
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = linkRef->getReceiverElement();
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = linkRef->getSourceElement();

    if ( visibilityCount != 0 ) {
        // Actually compute the form factors
        if ( linkRef->getNumberOfBasisFunctionsOnReceiver() == 1 && linkRef->getNumberOfBasisFunctionsOnSource() == 1 ) {
            // Constant (1) basis functions is used on clusters
            FormFactorClusteredStrategy::doConstantAreaToAreaFormFactor(linkRef, receiverCubatureRuleRef, sourceCubatureRuleRef, GxyRef);
        } else {
            // So far only linear (3) basis functions being used. Quadratic and cubic not being selected
            doHigherOrderAreaToAreaFormFactor(linkRef, receiverCubatureRuleRef, sourceCubatureRuleRef, GxyRef, galerkinStateRef);
        }
    }

    if ( galerkinStateRef->getClusteringStrategy() == GalerkinClusteringStrategy::ISOTROPIC
        && (receiverElementRef->isCluster() || sourceElementRef->isCluster()) ) {
        linkRef->setDeltaK(static_cast<double>(maximumKernelValue * sourceElementRef->getArea()));
    }

    // Returns the visibility: basically the fraction of rays that did not hit an occluder
    if ( sourceCubatureRuleRef != nullptr && receiverCubatureRuleRef != nullptr ) {
        linkRef->setVisibility(static_cast<unsigned char>(static_cast<unsigned>(255.0 * static_cast<double>(visibilityCount) /
            static_cast<double>(receiverCubatureRuleRef->getNumberOfNodes() * sourceCubatureRuleRef->getNumberOfNodes()))));
    }

    if ( galerkinStateRef->getExactVisibility() && occludersTested && linkRef->getVisibility() == 255 ) {
        // Not full visibility, we missed the shadow!
        linkRef->setVisibility(254);
    }
}

/**
The few rays of a cluster only test some of its points, so all of them may be
stopped while a part of what it has inside is seen. Then the link is not
forgotten: it carries no light, and its error is all the light that the pair
would exchange without occluders. So the oracle divides the clusters of the
pairs that matter, until the surfaces decide. Nothing changes in a link that
has some visibility, or between two surfaces
@param unoccludedKernelValue the maximum kernel of the node pairs, without visibility
*/
void
FormFactorStrategy::keepHiddenCluster(Interaction *linkRef, const double unoccludedKernelValue) {
    const bool hasCluster = linkRef->getReceiverElement()->isCluster() || linkRef->getSourceElement()->isCluster();
    if ( linkRef->getVisibility() != 0 || !hasCluster || unoccludedKernelValue <= 0.0 ) {
        return;
    }
    for ( int i = 0; i < linkRef->getNumberOfBasisFunctionsOnReceiver() * linkRef->getNumberOfBasisFunctionsOnSource(); i++ ) {
        linkRef->getK()[i] = 0.0;
    }
    linkRef->setNumberOfReceiverCubaturePositions(1);
    linkRef->setDeltaK(unoccludedKernelValue * linkRef->getSourceElement()->getArea());
    linkRef->setVisibility(1);
}

/**
Area (or volume) to area (or volume) form factor:

IN:
  - link->receiverElement
  - link->sourceElement
  - link->numberOfBasisFunctionsOnReceiver
  - link->numberOfBasisFunctionsOnSource: receiver and source element
    and the number of basis functions to consider on them.
  - geometryShadowList: a list of possible occluders

OUT:
 - link->K: generalized form factor / form factors
 - link->deltaK: error estimation coefficients (to be used in the refinement oracle
   hierarchicRefinementEvaluateInteraction)
 - link->numberOfReceiverCubaturePositions: number of error estimation coefficients (only 1 for the moment)
 - link->visibility: visibility factor from 0 (totally occluded) to 255 (total visibility)

Assumptions:
- The first basis function on the elements is constant and equal to 1
- The basis functions are orthonormal on their reference domain (unit square or standard triangle)
- The parameter mapping on the elements is uniform
- The cubature rules defined for triangles, quads and boxes provides sample points in 2D (z = 0) or 3D,
  allowing area to area, area to volume and volume to volume computations

With these assumptions, the jacobians are all constant and equal to the area
of the elements and the basis overlap matrices are the area of the element times
the unit matrix, see [BEKA1996].

We always use a constant approximation on clusters. For the form factor
computations, a cluster area of one fourth of it's total surface area
is used, see [SILL1995b].
*/
void
FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
    FormFactorWorkspace *formFactorWorkspaceRef,
    const GalerkinCandidateList *geometryShadowListRef,
    const bool isSceneGeometry,
    const bool isClusteredGeometry,
    Interaction *linkRef,
    const GalerkinState *galerkinStateRef,
    double epsilon)
{
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = linkRef->getReceiverElement();
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = linkRef->getSourceElement();

    if ( isDegeneratePair(receiverElementRef, sourceElementRef) ) {
        setDegenerateFormFactor(linkRef);
        return;
    }

    // If the receiver is another one than before, determine the cubature
    // rule to be used on it and the nodes (positions on the patch)
    // Very often, the source or receiver element is the same as the one in
    // the previous call of the function. The cubature rules, nodes and kernel
    // values of the last pair are kept in the form factor workspace
    /// BORROW: result of `FormFactorWorkspace::getReceiverNodes`; valid in this function; never
    /// deleted here.
    Vector3Dd *xRef = formFactorWorkspaceRef->getReceiverNodes();
    /// BORROW: result of `FormFactorWorkspace::getSourceNodes`; valid in this function; never
    /// deleted here.
    Vector3Dd *yRef = formFactorWorkspaceRef->getSourceNodes();
    /// BORROW: result of `FormFactorWorkspace::getKernel`; valid in this function; never deleted
    /// here.
    double (*GxyRef)[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES] = formFactorWorkspaceRef->getKernel();
    const bool sameReceiver = receiverElementRef == formFactorWorkspaceRef->getLastReceiver();
    const bool sameSource = sourceElementRef == formFactorWorkspaceRef->getLastSource();

    if ( !sameReceiver ) {
        /// BORROW: result of `FormFactorWorkspace::getReceiverCubatureRule`; valid in this
        /// function; never deleted here.
        const CubatureRule *ruleRef = formFactorWorkspaceRef->getReceiverCubatureRule();
        determineNodes(receiverElementRef, GalerkinRole::RECEIVER, galerkinStateRef, &ruleRef, xRef);
        formFactorWorkspaceRef->setReceiverCubatureRule(ruleRef);
    }

    // Same for the source element
    if ( !sameSource ) {
        /// BORROW: result of `FormFactorWorkspace::getSourceCubatureRule`; valid in this function;
        /// never deleted here.
        const CubatureRule *ruleRef = formFactorWorkspaceRef->getSourceCubatureRule();
        determineNodes(sourceElementRef, GalerkinRole::SOURCE, galerkinStateRef, &ruleRef, yRef);
        formFactorWorkspaceRef->setSourceCubatureRule(ruleRef);
    }
    /// BORROW: result of `FormFactorWorkspace::getReceiverCubatureRule`; valid in this function;
    /// never deleted here.
    const CubatureRule *receiveCubatureRuleRef = formFactorWorkspaceRef->getReceiverCubatureRule();
    /// BORROW: result of `FormFactorWorkspace::getSourceCubatureRule`; valid in this function;
    /// never deleted here.
    const CubatureRule *sourceCubatureRuleRef = formFactorWorkspaceRef->getSourceCubatureRule();

    // Evaluate the radiosity kernel between each pair of nodes on the source
    // and the receiver element if at least receiver or source changed since
    // last time
    if ( !sameReceiver || !sameSource ) {
        // Use shadow caching for accelerating occlusion detection
        ShadowCache shadowCache;

        const GalerkinRayExclusions exclusions = exclusionsOf(receiverElementRef, sourceElementRef, galerkinStateRef);
        double maximumKernelValue = 0.0; // Compute maximum un-occluded kernel value
        unsigned visibilityCount = 0; // Count the number of rays that "pass" occluders
        for ( int r = 0; receiveCubatureRuleRef != nullptr && r < receiveCubatureRuleRef->getNumberOfNodes(); r++ ) {
            for ( int s = 0; sourceCubatureRuleRef != nullptr && s < sourceCubatureRuleRef->getNumberOfNodes(); s++ ) {
                GxyRef[r][s] = evaluatePointsPairKernel(
                    &shadowCache,
                    visibilityWorkspaceRef,
                    formFactorWorkspaceRef,
                    &xRef[r],
                    &yRef[s],
                    receiverElementRef,
                    sourceElementRef,
                    geometryShadowListRef,
                    isSceneGeometry,
                    isClusteredGeometry,
                    galerkinStateRef,
                    exclusions,
                    epsilon);

                if ( GxyRef[r][s] > maximumKernelValue ) {
                    maximumKernelValue = GxyRef[r][s];
                }
                if ( java::Math::abs(GxyRef[r][s]) > epsilon ) {
                    visibilityCount++;
                }
            }
        }

        formFactorWorkspaceRef->setMaximumKernelValue(maximumKernelValue);
        formFactorWorkspaceRef->setVisibilityCount(visibilityCount);
        boundPointToAreaFormFactors(receiveCubatureRuleRef, sourceCubatureRuleRef, sourceElementRef->getArea(), GxyRef);
    }

    const double maximumKernelValue = formFactorWorkspaceRef->getMaximumKernelValue();
    const unsigned visibilityCount = formFactorWorkspaceRef->getVisibilityCount();

    completeFormFactor(
        linkRef,
        receiveCubatureRuleRef,
        sourceCubatureRuleRef,
        GxyRef,
        maximumKernelValue,
        visibilityCount,
        geometryShadowListRef != nullptr,
        galerkinStateRef);
    if ( visibilityCount == 0 && receiveCubatureRuleRef != nullptr && sourceCubatureRuleRef != nullptr ) {
        double unoccludedKernelValue = 0.0;
        for ( int r = 0; r < receiveCubatureRuleRef->getNumberOfNodes(); r++ ) {
            for ( int s = 0; s < sourceCubatureRuleRef->getNumberOfNodes(); s++ ) {
                Vector3Dd direction;
                const double distance = directionBetweenNodes(xRef[r], yRef[s], &direction, epsilon);
                if ( distance >= epsilon ) {
                    unoccludedKernelValue = java::Math::max(
                        unoccludedKernelValue, unoccludedKernel(direction, distance, receiverElementRef, sourceElementRef));
                }
            }
        }
        keepHiddenCluster(linkRef, unoccludedKernelValue);
    }

    // Remember receiver and source for next time
    formFactorWorkspaceRef->setLastPair(receiverElementRef, sourceElementRef);
}
