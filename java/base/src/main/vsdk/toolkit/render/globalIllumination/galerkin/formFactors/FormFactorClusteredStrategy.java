package vsdk.toolkit.render.globalIllumination.galerkin.formFactors;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;

public class FormFactorClusteredStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static final double KERNEL_BOUND_START = 1e30;

    public static void doConstantAreaToAreaFormFactor(
        Interaction link,
        CubatureRule cubatureRuleRcv,
        CubatureRule cubatureRuleSrc,
        double[][] Gxy)
    {
        GalerkinElement receiverElement = link.getReceiverElement();
        GalerkinElement sourceElement = link.getSourceElement();
        double Gx;
        double G = 0.0;
        double gMin = KERNEL_BOUND_START;
        double gMax = -KERNEL_BOUND_START;

        for ( int k = 0; k < cubatureRuleRcv.getNumberOfNodes(); k++ ) {
            Gx = 0.0;
            for ( int l = 0; l < cubatureRuleSrc.getNumberOfNodes(); l++ ) {
                Gx += cubatureRuleSrc.getWeight(l) * Gxy[k][l];
            }
            Gx *= sourceElement.getArea();

            G += cubatureRuleRcv.getWeight(k) * Gx;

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

        link.setK(0, (double)(receiverElement.getArea() * G));

        link.setDeltaK((double)(G - gMin));
        if ( gMax - G > link.getDeltaK() ) {
            link.setDeltaK((double)(gMax - G));
        }
        link.setNumberOfReceiverCubaturePositions((byte)1);
    }

    public static double geomListMultiResolutionVisibility(
        GalerkinCandidateList geometryOccluderList,
        ShadowCache shadowCache,
        Ray ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        GalerkinState galerkinState,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        double vis = 1.0;
        for ( int i = 0; geometryOccluderList != null && i < geometryOccluderList.size(); i++ ) {
            double v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                shadowCache, geometryOccluderList.getNode(i), geometryOccluderList, i,
                ray, rcvDist, srcSize, minimumFeatureSize, galerkinState, exclusions, epsilon);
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
    private static double occluderMultiResolutionVisibility(
        ShadowCache shadowCache,
        int node,
        GalerkinCandidateList candidates,
        int entry,
        Ray ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        GalerkinState galerkinState,
        GalerkinRayExclusions exclusions,
        double epsilon)
    {
        final GalerkinGeometryTable geometries = galerkinState.getGeometries();
        if ( exclusions.excludesNode(node) ) {
            return 1.0;
        }

        // A face set made by shaft culling is bounded and has no cluster element
        if ( node >= 0 && !geometries.isBounded(node) ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
        }

        double fSize = Double.MAX_VALUE;
        // Java: one-cell arrays for the C++ in-out pointers of clipRaySegment
        double[] tMinimum = {rcvDist * epsilon};
        double[] tMaximum = {rcvDist};
        final AxisAlignedBoundingBox boundingBox = node >= 0 ? geometries.getBounds(node) : candidates.getBounds(entry);
        Vector3Dd vectorTmp;
        final GalerkinElement cluster = galerkinState.clusterElement(node);

        vectorTmp = ray.getOrigin().add(ray.getDirection().multiply((double)tMinimum[0]));
        if ( !boundingBox.containsPointWithTolerance(vectorTmp, 0.0) ) {
            if ( !boundingBox.clipRaySegment(ray, tMinimum, tMaximum, epsilon) ) {
                return 1.0;
            }
            if ( cluster != null ) {
                double t = (tMinimum[0] + tMaximum[0]) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
                fSize = srcSize + rcvDist / t * (cluster.getBlockerSize() - srcSize);
            }
        }

        if ( fSize < minimumFeatureSize ) {
            double kappa = 0.0;
            double vol =
                    (boundingBox.extent(0) + epsilon) *
                    (boundingBox.extent(1) + epsilon) *
                    (boundingBox.extent(2) + epsilon);
            if ( cluster != null ) {
                kappa = cluster.getArea() / (4.0 * vol);
            }
            return Math.exp(-kappa * (tMaximum[0] - tMinimum[0]));
        } else {
            if ( node >= 0 && geometries.isAggregate(node) ) {
                double vis = 1.0;
                for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
                    double v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                        shadowCache, geometries.getItem(node, i), null, -1,
                        ray, rcvDist, srcSize, minimumFeatureSize, galerkinState, exclusions, epsilon);
                    if ( v < epsilon ) {
                        return 0.0;
                    } else {
                        vis *= v;
                    }
                }
                return vis;
            } else {
                final GalerkinFaceTable faces = galerkinState.getFaces();
                double[] maximumDistance = {rcvDist};
                final int hit = node >= 0
                    ? GalerkinOccluderTest.nodeFacesFirstHit(faces, geometries, node, ray, rcvDist * epsilon, maximumDistance, exclusions)
                    : GalerkinOccluderTest.faceSetFirstHit(faces, candidates, entry, ray, rcvDist * epsilon, maximumDistance, exclusions);
                if ( hit >= 0 ) {
                    shadowCache.addToShadowCache(hit);
                    return 0.0;
                } else {
                    return 1.0;
                }
            }
        }
    }
}
