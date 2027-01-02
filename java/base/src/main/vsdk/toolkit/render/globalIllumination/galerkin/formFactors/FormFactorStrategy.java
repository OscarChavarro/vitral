/**
All kind of form factor computations
*/

package vsdk.toolkit.render.globalIllumination.galerkin.formFactors;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix2x2;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShadowCache;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.FormFactorWorkspace;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinOccluderTest;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityWorkspace;

public class FormFactorStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static final double KERNEL_BOUND_START = 1e30;

    /// BORROW: `shadowCacheRef`, `workspaceRef`, `galerkinStateRef`: valid during the call.
    private static boolean cachedShadowTest(
        ShadowCache shadowCacheRef,
        Ray ray,
        double shortenedDistance,
        GalerkinRayExclusions exclusions,
        FormFactorWorkspace workspaceRef,
        GalerkinState galerkinStateRef,
        double epsilon) {
        double[] distance = workspaceRef.getKernelDistance();
        distance[0] = shortenedDistance;
        return shadowCacheRef.cacheHit(galerkinStateRef.getFaces(), ray, distance, exclusions, epsilon) >= 0;
    }

    /**
    Tests whether the ray intersects a candidate occluder (or, for the world
    lists, the scene). Returns -1 if the ray hits nothing. Returns an arbitrary
    hit face if the ray does intersect one or more geometries. Intersections
    further away than minimumDistance are ignored.
    */
    /// BORROW: `rayRef`, `candidatesRef`, `visibilityWorkspaceRef`, `shadowCacheRef`,
    /// `galerkinStateRef`, `workspaceRef`: valid during the call.
    private static int shadowTestDiscretization(
        Ray rayRef,
        GalerkinCandidateList candidatesRef,
        GalerkinVisibilityWorkspace visibilityWorkspaceRef,
        ShadowCache shadowCacheRef,
        double minimumDistance,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        GalerkinRayExclusions exclusions,
        FormFactorWorkspace workspaceRef,
        double epsilon)
    {
        /// BORROW: result of `FormFactorWorkspace.getShadowStatistics`; valid in this method.
        RenderRayStatistics shadowStatisticsRef = workspaceRef.getShadowStatistics();
        shadowStatisticsRef.recordShadowRay();
        final GalerkinFaceTable faces = galerkinStateRef.getFaces();
        double[] dist = workspaceRef.getShadowTestDistance();
        dist[0] = minimumDistance;
        int hit = shadowCacheRef.cacheHit(faces, rayRef, dist, exclusions, epsilon);
        if ( hit >= 0 ) {
            shadowStatisticsRef.recordShadowCacheHit();
            return hit;
        }

        if ( !isClusteredGeometry && !isSceneGeometry ) {
            hit = GalerkinOccluderTest.candidatesFirstHit(
                faces,
                galerkinStateRef.getGeometries(),
                candidatesRef,
                rayRef,
                epsilon * dist[0],
                dist,
                exclusions,
                epsilon);
        }
        else {
            hit = galerkinStateRef.getVisibility().anyFrontFaceHit(
                rayRef,
                epsilon * dist[0],
                dist,
                exclusions,
                visibilityWorkspaceRef);
        }

        if ( hit >= 0 ) {
            shadowCacheRef.addToShadowCache(hit);
        }
        return hit;
    }

    /**
Warns that two cubature nodes of an element pair are too close to interact
*/
    /// BORROW: `receiverElementRef`, `sourceElementRef`: valid during the call.
    public static void reportNodesTooClose(GalerkinElement receiverElementRef, GalerkinElement sourceElementRef) {
        Logger.reportMessage(null, Logger.WARNING, "evaluatePointsPairKernel", String.format("Nodes too close too each other (receiver id %d, source id %d)", receiverElementRef.getId(), sourceElementRef.getId()));
    }

    /**
This routine determines the cubature rule to be used on the given element
and computes the positions on the elements patch that correspond to the nodes
of the cubature rule on the element. The role (RECEIVER or SOURCE) is only
relevant for surface elements
*/
    /// BORROW: `elementRef`, `galerkinStateRef`, `crRef`, `xRef`: valid during the call.
    @SuppressWarnings("unused")
    private static void determineNodes(
        GalerkinElement elementRef,
        GalerkinRole role,
        GalerkinState galerkinStateRef,
        CubatureRule[] crRef,
        Vector3Dd[] xRef)
    {
        if ( elementRef.isCluster() ) {
            crRef[0] = galerkinStateRef.getClusterRule();
            AxisAlignedBoundingBox bb = AxisAlignedBoundingBox.empty();
            bb = elementRef.bounds(bb);
            double dx = bb.extent(0);
            double dy = bb.extent(1);
            double dz = bb.extent(2);
            double minX = bb.getMin().x();
            double minY = bb.getMin().y();
            double minZ = bb.getMin().z();
            for ( int k = 0; k < crRef[0].getNumberOfNodes(); k++ ) {
                xRef[k] = new Vector3Dd(minX + (double)(crRef[0].getU(k) * dx), minY + (double)(crRef[0].getV(k) * dy), minZ + (double)(crRef[0].getT(k) * dz));
            }
            return;
        }

        switch ( elementRef.getFace().getNumberOfVertices() ) {
            case 3:
                crRef[0] = (role == GalerkinRole.RECEIVER)
                    ? galerkinStateRef.getReceiverTriangleCubatureRule()
                    : galerkinStateRef.getSourceTriangleCubatureRule();
                break;
            case 4:
                crRef[0] = (role == GalerkinRole.RECEIVER)
                    ? galerkinStateRef.getReceiverQuadCubatureRule()
                    : galerkinStateRef.getSourceQuadCubatureRule();
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "determineNodes", "Can only handle triangular and quadrilateral patches");
        }

        Matrix2x2 topTransform = elementRef.getTransformToParent() != null ? elementRef.topTransform() : null;
        boolean hasTopTransform = topTransform != null;

        for ( int k = 0; crRef[0] != null && k < crRef[0].getNumberOfNodes(); k++ ) {
            Vector2Dd node = new Vector2Dd((double)crRef[0].getU(k), (double)crRef[0].getV(k));
            if ( hasTopTransform ) {
                node = topTransform.transformPoint(node);
            }
            xRef[k] = elementRef.getFace().uniformPointAt(node.x(), node.y());
        }
    }

    /**
    Computes the radiosity kernel without visibility, for the unit direction from a node of the
    source to one of the receiver and the distance between them. It is 0 when the nodes do not
    face each other. Equation [BEKA1996](1), without reflectivity term
    */
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; released with its tree by the solver.
    private static double unoccludedKernel(
        final Vector3Dd direction,
        double distance,
        GalerkinElement receiverElementRef,
        GalerkinElement sourceElementRef)
    {
        double cosThetaY;
        if ( sourceElementRef.isCluster() ) {
            cosThetaY = 0.25;
        }
        else {
            cosThetaY = direction.dotProduct(sourceElementRef.getFace().getNormal());
            if ( cosThetaY <= 0.0 ) {
                return 0.0;
            }
        }

        double cosThetaX;
        if ( receiverElementRef.isCluster() ) {
            cosThetaX = 0.25;
        }
        else {
            cosThetaX = -direction.dotProduct(receiverElementRef.getFace().getNormal());
            if ( cosThetaX <= 0.0 ) {
                return 0.0;
            }
        }

        return cosThetaX * cosThetaY / (Math.PI * distance * distance);
    }

    /// BORROW: `shadowCacheRef`, `visibilityWorkspaceRef`, `xRef`, `yRef`, `shadowGeometryListRef`,
    /// `galerkinStateRef`, `workspaceRef`: valid during the call.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; released with its tree by the solver.
    private static double evaluatePointsPairKernel(
        ShadowCache shadowCacheRef,
        GalerkinVisibilityWorkspace visibilityWorkspaceRef,
        Vector3Dd xRef,
        Vector3Dd yRef,
        GalerkinElement receiverElementRef,
        GalerkinElement sourceElementRef,
        GalerkinCandidateList shadowGeometryListRef,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        GalerkinState galerkinStateRef,
        GalerkinRayExclusions exclusions,
        FormFactorWorkspace workspaceRef,
        double epsilon)
    {
        // Trace the ray from source to receiver (y to x) to handle one-sided surfaces correctly
        Ray ray = Ray.fromAffine(yRef, xRef.subtract(yRef));
        double distance = ray.getDirection().length();

        // Don't allow too nearby nodes to interact
        if ( distance < epsilon ) {
            if ( !workspaceRef.deferNodesTooClose(receiverElementRef, sourceElementRef) ) {
                reportNodesTooClose(receiverElementRef, sourceElementRef);
            }
            return 0.0;
        }
        ray = ray.withDirection(ray.getDirection().multiplyByInverse((double)distance, epsilon));

        final double formFactorKernelTerm =
            unoccludedKernel(ray.getDirection(), distance, receiverElementRef, sourceElementRef);
        if ( formFactorKernelTerm <= 0.0 ) {
            return 0.0;
        }
        double shortenedDistance = (double)(distance * (1.0 - epsilon));

        double visibilityFactor;
        if ( shadowGeometryListRef == null || shadowGeometryListRef.size() == 0 ) {
            visibilityFactor = 1.0;
        }
        else if ( galerkinStateRef.getMultiResolutionVisibility() == 0 ) {
            final int h = shadowTestDiscretization(
                ray,
                shadowGeometryListRef,
                visibilityWorkspaceRef,
                shadowCacheRef,
                shortenedDistance,
                isSceneGeometry,
                isClusteredGeometry,
                galerkinStateRef,
                exclusions,
                workspaceRef, epsilon);
            visibilityFactor = (h < 0) ? 1.0 : 0.0;
        }
        else if ( cachedShadowTest(shadowCacheRef, ray, shortenedDistance, exclusions, workspaceRef, galerkinStateRef, epsilon) ) {
            visibilityFactor = 0.0;
        }
        else {
            double minimumFeatureSize = 2.0
                * (double)Math.sqrt(galerkinStateRef.getRadiometry().getTotalArea() * galerkinStateRef.getRelMinElemArea() / Math.PI);
            visibilityFactor = FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
                shadowGeometryListRef,
                shadowCacheRef,
                ray,
                shortenedDistance,
                sourceElementRef.getBlockerSize(),
                minimumFeatureSize,
                galerkinStateRef,
                exclusions, epsilon);
        }

        return formFactorKernelTerm * visibilityFactor;
    }

    /// BORROW: `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `geometryShadowListRef`,
    /// `linkRef`, `galerkinStateRef`: valid during the call.
    public static void computeAreaToAreaFormFactorVisibility(
        GalerkinVisibilityWorkspace visibilityWorkspaceRef,
        FormFactorWorkspace formFactorWorkspaceRef,
        GalerkinCandidateList geometryShadowListRef,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        Interaction linkRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = linkRef.getSourceElement();
        if ( receiverElementRef.isCluster() || sourceElementRef.isCluster() ) {
            AxisAlignedBoundingBox sourceBoundingBox = AxisAlignedBoundingBox.empty();
            AxisAlignedBoundingBox receiverBoundingBox = AxisAlignedBoundingBox.empty();
            receiverBoundingBox = receiverElementRef.bounds(receiverBoundingBox);
            sourceBoundingBox = sourceElementRef.bounds(sourceBoundingBox);
            if ( !receiverBoundingBox.isDisjointFrom(sourceBoundingBox) ) {
                clearK(linkRef);
                linkRef.setDeltaK(1.0);
                linkRef.setNumberOfReceiverCubaturePositions((byte)1);
                linkRef.setVisibility((byte)128);
                return;
            }
        }
        else if ( receiverElementRef == sourceElementRef ) {
            clearK(linkRef);
            linkRef.setDeltaK(0.0);
            linkRef.setNumberOfReceiverCubaturePositions((byte)1);
            linkRef.setVisibility((byte)0);
            return;
        }

        // If the receiver is another one than before, determine the cubature rule to be
        // used on it and the nodes (positions on the patch); same for the source element
        // The cubature rules, nodes and kernel values of the last pair are kept
        // in the form factor workspace
        Vector3Dd[] cachedX = formFactorWorkspaceRef.getReceiverNodes();
        Vector3Dd[] cachedY = formFactorWorkspaceRef.getSourceNodes();
        double[][] cachedGxy = formFactorWorkspaceRef.getKernel();
        final boolean sameReceiver = receiverElementRef == formFactorWorkspaceRef.getLastReceiver();
        final boolean sameSource = sourceElementRef == formFactorWorkspaceRef.getLastSource();
        if ( !sameReceiver ) {
            CubatureRule[] receiverCubatureRuleRef = new CubatureRule[] {formFactorWorkspaceRef.getReceiverCubatureRule()};
            determineNodes(receiverElementRef, GalerkinRole.RECEIVER, galerkinStateRef, receiverCubatureRuleRef, cachedX);
            formFactorWorkspaceRef.setReceiverCubatureRule(receiverCubatureRuleRef[0]);
        }
        if ( !sameSource ) {
            CubatureRule[] sourceCubatureRuleRef = new CubatureRule[] {formFactorWorkspaceRef.getSourceCubatureRule()};
            determineNodes(sourceElementRef, GalerkinRole.SOURCE, galerkinStateRef, sourceCubatureRuleRef, cachedY);
            formFactorWorkspaceRef.setSourceCubatureRule(sourceCubatureRuleRef[0]);
        }

        /// BORROW: result of `FormFactorWorkspace.getReceiverCubatureRule`; valid in this method.
        CubatureRule receiverCubatureRuleRef = formFactorWorkspaceRef.getReceiverCubatureRule();
        /// BORROW: result of `FormFactorWorkspace.getSourceCubatureRule`; valid in this method.
        CubatureRule sourceCubatureRuleRef = formFactorWorkspaceRef.getSourceCubatureRule();
        // Evaluate the radiosity kernel between each pair of nodes on the source and the
        // receiver element only if at least the receiver or the source changed since last time
        if ( !sameReceiver || !sameSource ) {
            ShadowCache shadowCache = new ShadowCache();
            // Exclude the faces (and their twins) in order to avoid immediate
            // self-intersections, and the faces below a cluster
            /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
            final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
            /// BORROW: result of `GalerkinState.getGeometries`; valid in this method.
            final GalerkinGeometryTable geometriesRef = galerkinStateRef.getGeometries();
            final int receiverFace = receiverElementRef.isCluster() ? -1 : receiverElementRef.getFaceIndex();
            final int sourceFace = sourceElementRef.isCluster() ? -1 : sourceElementRef.getFaceIndex();
            final int receiverTwin = receiverFace >= 0 ? facesRef.getTwin(receiverFace) : -1;
            final int sourceTwin = sourceFace >= 0 ? facesRef.getTwin(sourceFace) : -1;
            final int receiverNode = receiverElementRef.isCluster() ? receiverElementRef.getNode() : -1;
            final int sourceNode = sourceElementRef.isCluster() ? sourceElementRef.getNode() : -1;
            final int receiverFirstFace = receiverNode >= 0 ? geometriesRef.getFirstFace(receiverNode) : 0;
            final int receiverLastFace = receiverNode >= 0 ? geometriesRef.getLastFace(receiverNode) : -1;
            final int sourceFirstFace = sourceNode >= 0 ? geometriesRef.getFirstFace(sourceNode) : 0;
            final int sourceLastFace = sourceNode >= 0 ? geometriesRef.getLastFace(sourceNode) : -1;
            final GalerkinRayExclusions exclusions = new GalerkinRayExclusions(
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


            double cachedMaximumKernelValue = 0.0;
            int cachedVisibilityCount = 0;
            for ( int r = 0; receiverCubatureRuleRef != null && r < receiverCubatureRuleRef.getNumberOfNodes(); r++ ) {
                for ( int s = 0; sourceCubatureRuleRef != null && s < sourceCubatureRuleRef.getNumberOfNodes(); s++ ) {
                    cachedGxy[r][s] = evaluatePointsPairKernel(
                        shadowCache,
                        visibilityWorkspaceRef,
                        cachedX[r],
                        cachedY[s],
                        receiverElementRef,
                        sourceElementRef,
                        geometryShadowListRef,
                        isSceneGeometry,
                        isClusteredGeometry,
                        galerkinStateRef,
                        exclusions,
                        formFactorWorkspaceRef, epsilon);
                    if ( cachedGxy[r][s] > cachedMaximumKernelValue ) {
                        cachedMaximumKernelValue = cachedGxy[r][s];
                    }
                    if ( Math.abs(cachedGxy[r][s]) > epsilon ) {
                        cachedVisibilityCount++;
                    }
                }
            }

            formFactorWorkspaceRef.setMaximumKernelValue(cachedMaximumKernelValue);
            formFactorWorkspaceRef.setVisibilityCount(cachedVisibilityCount);
            boundPointToAreaFormFactors(receiverCubatureRuleRef, sourceCubatureRuleRef, sourceElementRef.getArea(), cachedGxy);
        }

        double maximumKernelValue = formFactorWorkspaceRef.getMaximumKernelValue();
        double[][] Gxy = cachedGxy;
        int visibilityCount = formFactorWorkspaceRef.getVisibilityCount();

        if ( visibilityCount != 0 ) {
            if ( linkRef.getNumberOfBasisFunctionsOnReceiver() == 1 && linkRef.getNumberOfBasisFunctionsOnSource() == 1 ) {
                FormFactorClusteredStrategy.doConstantAreaToAreaFormFactor(
                    linkRef, receiverCubatureRuleRef, sourceCubatureRuleRef, Gxy);
            }
            else {
                doHigherOrderAreaToAreaFormFactor(
                    linkRef, receiverCubatureRuleRef, sourceCubatureRuleRef, Gxy, galerkinStateRef);
            }
        }

        formFactorWorkspaceRef.setLastPair(receiverElementRef, sourceElementRef);

        if ( galerkinStateRef.getClusteringStrategy() == GalerkinClusteringStrategy.ISOTROPIC
            && (receiverElementRef.isCluster() || sourceElementRef.isCluster()) ) {
            linkRef.setDeltaK((double)(maximumKernelValue * sourceElementRef.getArea()));
        }

        if ( sourceCubatureRuleRef != null && receiverCubatureRuleRef != null ) {
            linkRef.setVisibility((byte)(int)(255.0 * (double)visibilityCount /
                (double)(receiverCubatureRuleRef.getNumberOfNodes() * sourceCubatureRuleRef.getNumberOfNodes())));
        }

        if ( galerkinStateRef.getExactVisibility() != 0 && geometryShadowListRef != null && (linkRef.getVisibility() & 0xFF) == 255 ) {
            linkRef.setVisibility((byte)254);
        }

        if ( visibilityCount == 0 && receiverCubatureRuleRef != null && sourceCubatureRuleRef != null ) {
            double unoccludedKernelValue = 0.0;
            for ( int r = 0; r < receiverCubatureRuleRef.getNumberOfNodes(); r++ ) {
                for ( int s = 0; s < sourceCubatureRuleRef.getNumberOfNodes(); s++ ) {
                    final Vector3Dd difference = cachedX[r].subtract(cachedY[s]);
                    final double distance = difference.length();
                    if ( distance >= epsilon ) {
                        unoccludedKernelValue = Math.max(unoccludedKernelValue, unoccludedKernel(
                            difference.multiplyByInverse(distance, epsilon), distance,
                            receiverElementRef, sourceElementRef));
                    }
                }
            }
            keepHiddenCluster(linkRef, unoccludedKernelValue);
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
    /// BORROW: `linkRef`: valid during the call.
    private static void keepHiddenCluster(Interaction linkRef, double unoccludedKernelValue) {
        final boolean hasCluster = linkRef.getReceiverElement().isCluster() || linkRef.getSourceElement().isCluster();
        if ( linkRef.getVisibility() != 0 || !hasCluster || unoccludedKernelValue <= 0.0 ) {
            return;
        }
        clearK(linkRef);
        linkRef.setNumberOfReceiverCubaturePositions((byte)1);
        linkRef.setDeltaK(unoccludedKernelValue * linkRef.getSourceElement().getArea());
        linkRef.setVisibility((byte)1);
    }

    /** Clears the coefficients of the link, as the early returns of C++ do */
    /// BORROW: `linkRef`: valid during the call.
    private static void clearK(Interaction linkRef) {
        if ( linkRef.getNumberOfBasisFunctionsOnReceiver() == 1 && linkRef.getNumberOfBasisFunctionsOnSource() == 1 ) {
            linkRef.setK(0, 0.0);
        } else {
            for ( int i = 0;
                  i < linkRef.getNumberOfBasisFunctionsOnReceiver() * linkRef.getNumberOfBasisFunctionsOnSource();
                  i++ ) {
                linkRef.setK(i, 0.0);
            }
        }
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
    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`: valid during the call.
    static void boundPointToAreaFormFactors(
        CubatureRule receiverCubatureRuleRef,
        CubatureRule sourceCubatureRuleRef,
        double sourceArea,
        double[][] GxyRef)
    {
        for ( int k = 0; receiverCubatureRuleRef != null && sourceCubatureRuleRef != null && k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
            double g = 0.0;
            for ( int l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++ ) {
                g += sourceCubatureRuleRef.getWeight(l) * GxyRef[k][l];
            }
            g *= sourceArea;
            if ( g > 1.0 ) {
                final double scale = 1.0 / g;
                for ( int l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++ ) {
                    GxyRef[k][l] *= scale;
                }
            }
        }
    }

    /// BORROW: `twoPatchesInteractionRef`, `receiverCubatureRuleRef`, `sourceCubatureRuleRef`,
    /// `GxyRef`, `galerkinStateRef`: valid during the call.
    @SuppressWarnings("unused")
    private static void doHigherOrderAreaToAreaFormFactor(
        Interaction twoPatchesInteractionRef,
        CubatureRule receiverCubatureRuleRef,
        CubatureRule sourceCubatureRuleRef,
        double[][] GxyRef,
        GalerkinState galerkinStateRef)
    {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = twoPatchesInteractionRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = twoPatchesInteractionRef.getSourceElement();

        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this method.
        GalerkinBasis receiverBasisRef = receiverElementRef.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(receiverElementRef.getFace().getNumberOfVertices());
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this method.
        GalerkinBasis sourceBasisRef = sourceElementRef.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(sourceElementRef.getFace().getNumberOfVertices());

        /// BORROW: result of `GalerkinElement.getRadiance`, result of
        /// `GalerkinElement.getUnShotRadiance`; valid in this method.
        ColorRgbCell[] sourceRadianceRef = (galerkinStateRef.getGalerkinIterationMethod() == vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod.SOUTH_WELL)
            ? sourceElementRef.getUnShotRadiance()
            : sourceElementRef.getRadiance();

        ColorRgb[] deltaRadiance = new ColorRgb[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int i = 0; i < deltaRadiance.length; i++ ) {
            deltaRadiance[i] = new ColorRgb();
        }
        double[] gMin = new double[] {KERNEL_BOUND_START};
        double[] gMax = new double[] {-KERNEL_BOUND_START};

        computeInteractionFormFactor(
            receiverCubatureRuleRef,
            sourceCubatureRuleRef,
            GxyRef,
            sourceElementRef,
            receiverElementRef,
            sourceBasisRef,
            receiverBasisRef,
            sourceRadianceRef,
            gMin,
            gMax,
            deltaRadiance,
            twoPatchesInteractionRef);

        computeInteractionError(
            receiverCubatureRuleRef,
            receiverElementRef,
            gMin[0],
            gMax[0],
            sourceRadianceRef,
            deltaRadiance,
            twoPatchesInteractionRef);
    }

    /// BORROW: `receiverCubatureRuleRef`, `receiverElementRef`, `sourceRadianceRef`,
    /// `deltaRadianceRef`, `linkRef`: valid during the call.
    @SuppressWarnings("unused")
    private static void computeInteractionError(
        CubatureRule receiverCubatureRuleRef,
        GalerkinElement receiverElementRef,
        double gMin,
        double gMax,
        ColorRgbCell[] sourceRadianceRef,
        ColorRgb[] deltaRadianceRef,
        Interaction linkRef)
    {
        if ( sourceRadianceRef[0].isBlack() ) {
            double gAverage = linkRef.getK(0) / receiverElementRef.getArea();
            linkRef.setDeltaK((double)(gMax - gAverage));
            if ( gAverage - gMin > linkRef.getDeltaK() ) {
                linkRef.setDeltaK((double)(gAverage - gMin));
            }
        }
        else {
            linkRef.setDeltaK(0.0);
            for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                deltaRadianceRef[k] = deltaRadianceRef[k].divide(sourceRadianceRef[0].toColorRgb());
                double delta = Math.abs(deltaRadianceRef[k].maximumComponent());
                if ( delta > linkRef.getDeltaK() ) {
                    linkRef.setDeltaK((double)delta);
                }
            }
        }
        linkRef.setNumberOfReceiverCubaturePositions((byte)1);
    }

    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`, `sourceElementRef`,
    /// `receiverElementRef`, `sourceBasisRef`, `receiverBasisRef`, `sourceRadianceRef`, `gMinRef`,
    /// `gMaxRef`, `deltaRadianceRef`, `twoPatchesInteractionRef`: valid during the call.
    @SuppressWarnings("unused")
    private static void computeInteractionFormFactor(
        CubatureRule receiverCubatureRuleRef,
        CubatureRule sourceCubatureRuleRef,
        double[][] GxyRef,
        GalerkinElement sourceElementRef,
        GalerkinElement receiverElementRef,
        vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis sourceBasisRef,
        vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis receiverBasisRef,
        ColorRgbCell[] sourceRadianceRef,
        double[] gMinRef,
        double[] gMaxRef,
        ColorRgb[] deltaRadianceRef,
        Interaction twoPatchesInteractionRef)
    {
        double[][] receiverPhi = new double[GalerkinBasis.MAX_BASIS_SIZE][FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
            if ( receiverElementRef.isCluster() ) {
                if ( twoPatchesInteractionRef.getNumberOfBasisFunctionsOnReceiver() != 1 ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on receiver cluster is not possible");
                }
                receiverPhi[0][k] = 1.0;
            }
            else {
                for ( int alpha = 0; alpha < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnReceiver() && receiverBasisRef != null; alpha++ ) {
                    receiverPhi[alpha][k] = receiverBasisRef.getFunction(alpha).evaluate(receiverCubatureRuleRef.getU(k), receiverCubatureRuleRef.getV(k));
                }
            }
        }

        double[] sourcePhi = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
            deltaRadianceRef[k] = new ColorRgb(0.0, 0.0, 0.0);
        }

        for ( int beta = 0; beta < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnSource(); beta++ ) {
            if ( sourceElementRef.isCluster() ) {
                if ( beta > 0 ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on source cluster is not possible");
                }
                for ( int l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++ ) {
                    sourcePhi[l] = 1.0;
                }
            }
            else {
                for ( int l = 0; l < sourceCubatureRuleRef.getNumberOfNodes() && sourceBasisRef != null; l++ ) {
                    sourcePhi[l] = sourceBasisRef.getFunction(beta).evaluate(sourceCubatureRuleRef.getU(l), sourceCubatureRuleRef.getV(l));
                }
            }

            double[] gBeta = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
            double[] deltaBeta = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
            for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                gBeta[k] = 0.0;
                for ( int l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++ ) {
                    gBeta[k] += sourceCubatureRuleRef.getWeight(l) * GxyRef[k][l] * sourcePhi[l];
                }
                gBeta[k] *= sourceElementRef.getArea();
                deltaBeta[k] = -gBeta[k];
            }

            for ( int alpha = 0; alpha < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnReceiver(); alpha++ ) {
                double gAlphaBeta = 0.0;
                for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                    gAlphaBeta += receiverCubatureRuleRef.getWeight(k) * receiverPhi[alpha][k] * gBeta[k];
                }
                twoPatchesInteractionRef.setK(alpha * twoPatchesInteractionRef.getNumberOfBasisFunctionsOnSource() + beta, (double)(receiverElementRef.getArea() * gAlphaBeta));
                for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                    deltaBeta[k] += gAlphaBeta * receiverPhi[alpha][k];
                }
            }

            for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                deltaRadianceRef[k] = deltaRadianceRef[k].addScaled((double)deltaBeta[k], sourceRadianceRef[beta].toColorRgb());
            }

            if ( beta == 0 ) {
                for ( int k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++ ) {
                    if ( gBeta[k] < gMinRef[0] ) {
                        gMinRef[0] = gBeta[k];
                    }
                    if ( gBeta[k] > gMaxRef[0] ) {
                        gMaxRef[0] = gBeta[k];
                    }
                }
            }
        }
    }
}
