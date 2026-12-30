package vsdk.toolkit.render.globalIllumination.galerkin.formFactors;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinCandidateList;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinOccluderTest;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.ShadowCache;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;

public class FormFactorClusteredStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static final double KERNEL_BOUND_START = 1e30;

    /// BORROW: `linkRef`, `cubatureRuleRcvRef`, `cubatureRuleSrcRef`, `GxyRef`: valid during the
    /// call.
    public static void doConstantAreaToAreaFormFactor(
        Interaction linkRef,
        CubatureRule cubatureRuleRcvRef,
        CubatureRule cubatureRuleSrcRef,
        double[][] GxyRef)
    {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this method.
        GalerkinElement receiverElementRef = linkRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this method.
        GalerkinElement sourceElementRef = linkRef.getSourceElement();
        double Gx;
        double G = 0.0;
        double gMin = KERNEL_BOUND_START;
        double gMax = -KERNEL_BOUND_START;

        for ( int k = 0; k < cubatureRuleRcvRef.getNumberOfNodes(); k++ ) {
            Gx = 0.0;
            for ( int l = 0; l < cubatureRuleSrcRef.getNumberOfNodes(); l++ ) {
                Gx += cubatureRuleSrcRef.getWeight(l) * GxyRef[k][l];
            }
            Gx *= sourceElementRef.getArea();

            G += cubatureRuleRcvRef.getWeight(k) * Gx;

            if ( Gx > gMax ) {
                gMax = Gx;
            }
            if ( Gx < gMin ) {
                gMin = Gx;
            }
        }
        // The constant cluster kernel (0.25 cosine terms, cubature nodes on bounding box
        // corners) can produce a form factor G = K / receiverArea far above 1 for nearly
        // touching clusters (e.g. the office3 bookshelf boards, ~1 cm apart): sample node
        // pairs almost coincide and 1/(PI*d^2) explodes. Reciprocal links with G > 1 form a
        // feedback loop with gain above 1 that makes the radiosity solution diverge (red
        // glow on the shelf). Energy conservation bounds any real form factor by 1, so the
        // estimate is clamped here; legitimate links always satisfy G < 1 and are unaffected.
        if ( G > 1.0 ) {
            G = 1.0;
        }

        linkRef.setK(0, (double)(receiverElementRef.getArea() * G));

        linkRef.setDeltaK((double)(G - gMin));
        if ( gMax - G > linkRef.getDeltaK() ) {
            linkRef.setDeltaK((double)(gMax - G));
        }
        linkRef.setNumberOfReceiverCubaturePositions((byte)1);
    }

    /// BORROW: `geometryOccluderListRef`, `shadowCacheRef`, `rayRef`, `galerkinStateRef`: valid
    /// during the call.
    public static double geomListMultiResolutionVisibility(
        GalerkinCandidateList geometryOccluderListRef,
        ShadowCache shadowCacheRef,
        Ray rayRef,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        GalerkinState galerkinStateRef,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        double vis = 1.0;
        for ( int i = 0; geometryOccluderListRef != null && i < geometryOccluderListRef.size(); i++ ) {
            double v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                shadowCacheRef, geometryOccluderListRef.getNode(i), geometryOccluderListRef, i,
                rayRef, rcvDist, srcSize, minimumFeatureSize, galerkinStateRef, exclusions, epsilon);
            if ( v < epsilon ) {
                return 0.0;
            } else {
                vis *= v;
            }
        }
        return vis;
    }

    /**
    Visibility through one occluder: a node of the geometry table (with its
    cluster element, if any) or, when node is -1, the face set of an entry of
    a candidate list (entry of candidates)
    */
    /// BORROW: `shadowCacheRef`, `candidatesRef`, `rayRef`, `galerkinStateRef`: valid during the
    /// call.
    private static double occluderMultiResolutionVisibility(
        ShadowCache shadowCacheRef,
        int node,
        GalerkinCandidateList candidatesRef,
        int entry,
        Ray rayRef,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        GalerkinState galerkinStateRef,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this method.
        final GalerkinGeometryTable geometriesRef = galerkinStateRef.getGeometries();
        if ( exclusions.excludesNode(node) ) {
            return 1.0;
        }

        // A face set made by shaft culling is bounded and has no cluster element
        if ( node >= 0 && !geometriesRef.isBounded(node) ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
        }

        double fSize = Double.MAX_VALUE;
        // Java: one-cell arrays for the C++ in-out pointers of clipRaySegment
        double[] tMinimum = {rcvDist * epsilon};
        double[] tMaximum = {rcvDist};
        /// BORROW: `getBounds`; valid in this method.
        final AxisAlignedBoundingBox boundingBoxRef = node >= 0 ? geometriesRef.getBounds(node) : candidatesRef.getBounds(entry);
        Vector3Dd vectorTmp;
        /// BORROW: result of `GalerkinState.clusterElement`; valid in this method.
        final GalerkinElement clusterRef = galerkinStateRef.clusterElement(node);

        vectorTmp = rayRef.getOrigin().add(rayRef.getDirection().multiply((double)tMinimum[0]));
        if ( !boundingBoxRef.containsPointWithTolerance(vectorTmp, 0.0) ) {
            if ( !boundingBoxRef.clipRaySegment(rayRef, tMinimum, tMaximum, epsilon) ) {
                return 1.0;
            }
            if ( clusterRef != null ) {
                double t = (tMinimum[0] + tMaximum[0]) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
                fSize = srcSize + rcvDist / t * (clusterRef.getBlockerSize() - srcSize);
            }
        }

        if ( fSize < minimumFeatureSize ) {
            double kappa = 0.0;
            double vol =
                    (boundingBoxRef.extent(0) + epsilon) *
                    (boundingBoxRef.extent(1) + epsilon) *
                    (boundingBoxRef.extent(2) + epsilon);
            if ( clusterRef != null ) {
                kappa = clusterRef.getArea() / (4.0 * vol);
            }
            return Math.exp(-kappa * (tMaximum[0] - tMinimum[0]));
        } else {
            if ( node >= 0 && geometriesRef.isAggregate(node) ) {
                double vis = 1.0;
                for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
                    double v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                        shadowCacheRef, geometriesRef.getItem(node, i), null, -1,
                        rayRef, rcvDist, srcSize, minimumFeatureSize, galerkinStateRef, exclusions, epsilon);
                    if ( v < epsilon ) {
                        return 0.0;
                    } else {
                        vis *= v;
                    }
                }
                return vis;
            } else {
                final GalerkinFaceTable faces = galerkinStateRef.getFaces();
                double[] maximumDistance = {rcvDist};
                final int hit = node >= 0
                    ? GalerkinOccluderTest.nodeFacesFirstHit(faces, geometriesRef, node, rayRef, rcvDist * epsilon, maximumDistance, exclusions)
                    : GalerkinOccluderTest.faceSetFirstHit(faces, candidatesRef, entry, rayRef, rcvDist * epsilon, maximumDistance, exclusions);
                if ( hit >= 0 ) {
                    shadowCacheRef.addToShadowCache(hit);
                    return 0.0;
                } else {
                    return 1.0;
                }
            }
        }
    }
}
