package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.TriangleFormFactor;

/** Fixed-sample form-factor estimate for pairs containing a cluster.
    Every sample pair uses the cosines of its two triangles (both must face
    each other), not the isotropic cosine 1/4 of [SILL1995a] (decision 15).
    Coincident samples require subdivision; the estimate alone is not valid. */
public final class ClusterTransport {
    // Distinct interior locations remain distinct when several area samples
    // select the same triangle; repeated centroids hide spatial variation.
    private static final double[] SAMPLE_U = { 0.2, 0.6, 0.2, 1.0 / 3.0 };
    private static final double[] SAMPLE_V = { 0.2, 0.2, 0.6, 1.0 / 3.0 };

    private double formFactor;
    private double minimumFactor;
    private double maximumFactor;
    private boolean coincidentSamples;

    public ClusterTransport() {
        formFactor = 0.0;
        minimumFactor = 0.0;
        maximumFactor = 0.0;
        coincidentSamples = false;
    }

    private static int sampleCount(ClusterEndpoint endpoint) {
        return endpoint.getCluster() != null ? endpoint.getCluster().getNumberOfSamples() : 4;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh.
    private static TriangleElement sampleTriangle(ClusterEndpoint endpoint, int index) {
        return endpoint.getCluster() != null ? endpoint.getCluster().getSample(index) : endpoint.getTriangle();
    }

    private static double surfaceArea(ClusterEndpoint endpoint) {
        return endpoint.getCluster() != null ? endpoint.getCluster().getArea() : endpoint.getTriangle().getArea();
    }

    /// BORROW: `triangleRef`: valid during the call.
    private static Vector3Dd samplePoint(TriangleElement triangleRef, int index) {
        return triangleRef.spacePointAt(SAMPLE_U[index % 4], SAMPLE_V[index % 4]);
    }

    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call.
    public void evaluate(ClusterPair pair, GalerkinVisibilityQuery visibilityQueryRef, WorkerScratch scratchRef,
        double epsilon) {
        final ClusterEndpoint receiver = pair.getReceiver();
        final ClusterEndpoint source = pair.getSource();
        final int nr = sampleCount(receiver);
        final int ns = sampleCount(source);
        formFactor = 0.0;
        minimumFactor = 0.0;
        maximumFactor = 0.0;
        coincidentSamples = false;
        if ( nr == 0 || ns == 0 ) {
            return;
        }
        for ( int i = 0; i < nr; i++ ) {
            /// BORROW: result of `sampleTriangle`; valid in this method.
            final TriangleElement rRef = sampleTriangle(receiver, i);
            final Vector3Dd x = samplePoint(rRef, i);
            double point = 0.0;
            for ( int j = 0; j < ns; j++ ) {
                /// BORROW: result of `sampleTriangle`; valid in this method.
                final TriangleElement sRef = sampleTriangle(source, j);
                final Vector3Dd y = samplePoint(sRef, j);
                Vector3Dd direction = x.subtract(y);
                final double distance = direction.length();
                if ( distance < epsilon || distance == 0.0 ) {
                    coincidentSamples = true;
                    continue;
                }
                direction = direction.multiply(1.0 / distance);
                // The cosines of the sample triangles, not the isotropic 1/4 of
                // [SILL1995a]: tried on the cube (decision 15), the isotropic term
                // underestimates the error of the cluster links of flat clusters
                // facing each other and stops their refinement early
                final double cs = direction.dotProduct(sRef.getMesh().getFrame().getNormal());
                final double cr = -direction.dotProduct(rRef.getMesh().getFrame().getNormal());
                if ( cs <= 0.0 || cr <= 0.0 ) {
                    continue;
                }
                if ( TriangleFormFactor.unoccluded(x, y, rRef, sRef, visibilityQueryRef, scratchRef, epsilon) ) {
                    point += cr * cs / (Math.PI * distance * distance);
                }
            }
            point *= surfaceArea(source) / ns;
            if ( point > 1.0 ) {
                point = 1.0;
            }
            if ( i == 0 || point < minimumFactor ) {
                minimumFactor = point;
            }
            if ( i == 0 || point > maximumFactor ) {
                maximumFactor = point;
            }
            formFactor += point / nr;
        }
    }

    public double getFormFactor() {
        return formFactor;
    }

    public double getMinimumFactor() {
        return minimumFactor;
    }

    public double getMaximumFactor() {
        return maximumFactor;
    }

    public boolean hasCoincidentSamples() {
        return coincidentSamples;
    }

    public ColorRgb estimateError(ClusterPair pair) {
        final ClusterEndpoint receiver = pair.getReceiver();
        final ClusterEndpoint source = pair.getSource();
        final ColorRgb rho = receiver.getCluster() != null ? receiver.getCluster().getMaximumReflectance()
            : receiver.getTriangle().getMesh().getReflectance();
        final ColorRgb low = source.getCluster() != null ? source.getCluster().getMinimumRadiance()
            : source.getTriangle().getRadiance();
        final ColorRgb high = source.getCluster() != null ? source.getCluster().getMaximumRadiance()
            : source.getTriangle().getRadiance();
        // Sampled extrema are an estimate, not a guaranteed mathematical bound
        // on form-factor or visibility variation between samples.
        return rho.multiply(high.multiply(maximumFactor).subtract(low.multiply(minimumFactor))).maximum(new ColorRgb());
    }
}
