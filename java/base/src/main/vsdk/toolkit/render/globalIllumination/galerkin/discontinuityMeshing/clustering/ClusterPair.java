package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;

/** A directed pair and the deterministic non-overlapping initial frontier. Immutable. */
public final class ClusterPair {
    private final ClusterEndpoint receiver;
    private final ClusterEndpoint source;

    public ClusterPair() {
        receiver = new ClusterEndpoint();
        source = new ClusterEndpoint();
    }

    public ClusterPair(ClusterEndpoint inReceiver, ClusterEndpoint inSource) {
        receiver = inReceiver;
        source = inSource;
    }

    public ClusterEndpoint getReceiver() {
        return receiver;
    }

    public ClusterEndpoint getSource() {
        return source;
    }

    /// BORROW: `outputRef`: valid during the call.
    private static void appendDisjoint(ClusterEndpoint receiver, ClusterEndpoint source, ArrayList<ClusterPair> outputRef) {
        if ( receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace() ) {
            outputRef.add(new ClusterPair(receiver, source));
            return;
        }
        // Both endpoints are triangles on the same patch: phase 1 excludes them.
        if ( receiver.getTriangle() != null && source.getTriangle() != null ) {
            return;
        }
        if ( receiver.getCluster() != null ) {
            for ( int i = 0; i < receiver.getNumberOfChildren(); i++ ) {
                appendDisjoint(receiver.getChild(i), source, outputRef);
            }
        }
        else {
            for ( int i = 0; i < source.getNumberOfChildren(); i++ ) {
                appendDisjoint(receiver, source.getChild(i), outputRef);
            }
        }
    }

    /// ARENA: `rootRef`: node of the `ClusterHierarchy` of the solver; released with the hierarchy.
    /// BORROW: `outputRef`: valid during the call.
    public static void buildInitial(ClusterNode rootRef, ArrayList<ClusterPair> outputRef) {
        outputRef.clear();
        if ( rootRef != null ) {
            appendDisjoint(new ClusterEndpoint(rootRef), new ClusterEndpoint(rootRef), outputRef);
        }
    }
}
