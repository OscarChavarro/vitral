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

    private static void appendDisjoint(ClusterEndpoint receiver, ClusterEndpoint source, ArrayList<ClusterPair> output) {
        if ( receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace() ) {
            output.add(new ClusterPair(receiver, source));
            return;
        }
        // Both endpoints are triangles on the same patch: phase 1 excludes them.
        if ( receiver.getTriangle() != null && source.getTriangle() != null ) {
            return;
        }
        if ( receiver.getCluster() != null ) {
            for ( int i = 0; i < receiver.getNumberOfChildren(); i++ ) {
                appendDisjoint(receiver.getChild(i), source, output);
            }
        }
        else {
            for ( int i = 0; i < source.getNumberOfChildren(); i++ ) {
                appendDisjoint(receiver, source.getChild(i), output);
            }
        }
    }

    public static void buildInitial(ClusterNode root, ArrayList<ClusterPair> output) {
        output.clear();
        if ( root != null ) {
            appendDisjoint(new ClusterEndpoint(root), new ClusterEndpoint(root), output);
        }
    }
}
