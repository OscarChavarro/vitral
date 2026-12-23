package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;

/** A directed pair and its fixed geometry/visibility samples. Immutable once built. */
public final class ClusterLink {
    private final ClusterPair pair;
    private final ClusterTransport transport;

    public ClusterLink() {
        pair = new ClusterPair();
        transport = new ClusterTransport();
    }

    public ClusterLink(ClusterPair inPair, GalerkinVisibilityQuery visibilityQuery, WorkerScratch scratch, double epsilon) {
        pair = inPair;
        transport = new ClusterTransport();
        transport.evaluate(pair, visibilityQuery, scratch, epsilon);
    }

    public ClusterPair getPair() {
        return pair;
    }

    public ClusterTransport getTransport() {
        return transport;
    }
}
