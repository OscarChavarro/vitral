package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinRayExclusions;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.ShadowRegions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

/**
Element-to-element form factor of two triangles by cubature: a rule on the
receiver and one on the source, the point-to-point kernel
cos(theta_x) cos(theta_y) / (pi r^2) times the visibility of a shadow ray
through the scene's visibility query, as the Galerkin engine computes it
([BEKA1996] equation 1). The point-to-source form factor at a receiver node
is bounded by 1 (see FormFactorStrategy.boundPointToAreaFormFactors for
why the cubature estimate exceeds it near shared edges). The visibility
class of the link decides: no link in the umbra, no shadow ray outside the
penumbra.
Stateless: the rules are given, the buffers are the worker's.

Java adaptation: the C++ out-parameter visibleKernel of kernel is the
worker's scratch cell (WorkerScratch.getVisibleKernel), and the source nodes
are the worker's scratch array (WorkerScratch.getSourceNodes).
*/
public final class TriangleFormFactor {
    private TriangleFormFactor() {
    }

    /** Whether the segment from y to x is free of front faces, the receiver and source patches excluded */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call.
    public static boolean unoccluded(
        Vector3Dd x,
        Vector3Dd y,
        TriangleElement receiverRef,
        TriangleElement sourceRef,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        Vector3Dd direction = x.subtract(y);
        final double distance = direction.length();
        if ( distance < epsilon ) {
            return true;
        }
        direction = direction.multiply(1.0 / distance);
        /// BORROW: result of `TriangleElement.getMesh`; valid in this method.
        final PatchMesh receiverMeshRef = receiverRef.getMesh();
        /// BORROW: result of `TriangleElement.getMesh`; valid in this method.
        final PatchMesh sourceMeshRef = sourceRef.getMesh();
        final GalerkinRayExclusions exclusions = new GalerkinRayExclusions(
            receiverMeshRef.getFaceIndex(),
            receiverMeshRef.getTwinFaceIndex(),
            sourceMeshRef.getFaceIndex(),
            sourceMeshRef.getTwinFaceIndex(),
            -1, 0, -1,
            -1, 0, -1);
        final Ray ray = Ray.fromAffine(y, direction);
        final double[] shortenedDistance = scratchRef.getShadowRayDistance();
        shortenedDistance[0] = distance * (1.0 - epsilon);
        scratchRef.countShadowRay();
        return visibilityQueryRef.anyFrontFaceHit(
            ray,
            epsilon * shortenedDistance[0],
            shortenedDistance,
            exclusions,
            scratchRef.getVisibilityWorkspace()) < 0;
    }

    /** The unoccluded kernel, and the visible one in scratch.getVisibleKernel()[0] */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call.
    private static double kernel(
        Vector3Dd x,
        Vector3Dd y,
        TriangleElement receiverRef,
        TriangleElement sourceRef,
        boolean sampleVisibility,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        final double[] visibleKernel = scratchRef.getVisibleKernel();
        visibleKernel[0] = 0.0;
        // From source to receiver (y to x), for the one-sided surfaces
        Vector3Dd direction = x.subtract(y);
        final double distance = direction.length();
        if ( distance < epsilon ) {
            return 0.0;
        }
        direction = direction.multiply(1.0 / distance);
        final double cosThetaY = direction.dotProduct(sourceRef.getMesh().getFrame().getNormal());
        if ( cosThetaY <= 0.0 ) {
            return 0.0;
        }
        final double cosThetaX = -direction.dotProduct(receiverRef.getMesh().getFrame().getNormal());
        if ( cosThetaX <= 0.0 ) {
            return 0.0;
        }
        final double value = cosThetaX * cosThetaY / (Math.PI * distance * distance);
        if ( !sampleVisibility || unoccluded(x, y, receiverRef, sourceRef, visibilityQueryRef, scratchRef, epsilon) ) {
            visibleKernel[0] = value;
        }
        return value;
    }

    /**
    The link from source to receiver, or null when the form factor is 0
    (facing away, in the umbra, or occluded at every cubature node)
    */
    /// ARENA: `receiverRef`, `sourceRef`: element of the tree of its `PatchMesh`; released with the
    /// patch mesh.
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleLink createLink(
        TriangleElement receiverRef,
        TriangleElement sourceRef,
        CubatureRule receiverRule,
        CubatureRule sourceRule,
        VisibilityClassifier classifier,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        final ShadowRegions.Visibility visibility = classifier.classify(receiverRef, sourceRef);
        if ( visibility == ShadowRegions.Visibility.OCCLUDED ) {
            return null;
        }
        final boolean sampleVisibility = visibility == ShadowRegions.Visibility.PARTIAL;
        final Vector3Dd[] sourceNode = scratchRef.getSourceNodes();
        final int numberOfSourceNodes = sourceRule.getNumberOfNodes();
        for ( int l = 0; l < numberOfSourceNodes; l++ ) {
            sourceNode[l] = sourceRef.spacePointAt(sourceRule.getU(l), sourceRule.getV(l));
        }
        final double[] visible = scratchRef.getVisibleKernel();

        double formFactor = 0.0;
        double unoccludedFormFactor = 0.0;
        double minimum = 0.0;
        double maximum = 0.0;
        for ( int k = 0; k < receiverRule.getNumberOfNodes(); k++ ) {
            final Vector3Dd x = receiverRef.spacePointAt(receiverRule.getU(k), receiverRule.getV(k));
            double pointFormFactor = 0.0;
            double unoccludedPointFormFactor = 0.0;
            for ( int l = 0; l < numberOfSourceNodes; l++ ) {
                unoccludedPointFormFactor += sourceRule.getWeight(l) * kernel(
                    x, sourceNode[l], receiverRef, sourceRef, sampleVisibility, visibilityQueryRef, scratchRef, epsilon);
                pointFormFactor += sourceRule.getWeight(l) * visible[0];
            }
            pointFormFactor *= sourceRef.getArea();
            unoccludedPointFormFactor *= sourceRef.getArea();
            if ( unoccludedPointFormFactor > 1.0 ) {
                // The same scale for both, so that the visible fraction is kept
                pointFormFactor /= unoccludedPointFormFactor;
                unoccludedPointFormFactor = 1.0;
            }
            formFactor += receiverRule.getWeight(k) * pointFormFactor;
            unoccludedFormFactor += receiverRule.getWeight(k) * unoccludedPointFormFactor;
            if ( k == 0 || pointFormFactor < minimum ) {
                minimum = pointFormFactor;
            }
            if ( k == 0 || pointFormFactor > maximum ) {
                maximum = pointFormFactor;
            }
        }

        if ( maximum <= 0.0 ) {
            return null;
        }
        return new TriangleLink(receiverRef, sourceRef, formFactor, minimum, maximum, unoccludedFormFactor, visibility);
    }
}
