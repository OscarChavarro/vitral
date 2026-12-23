package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;

/** Private output of one cluster-link relink task, merged in input order. */
public final class ClusterRelinkResult {
    private final ArrayList<ClusterLink> clusters;
    private final ArrayList<TriangleLink> triangles;
    private ClusterLink kept;

    public ClusterRelinkResult() {
        clusters = new ArrayList<>();
        triangles = new ArrayList<>();
        kept = null;
    }

    public void addCluster(ClusterLink link) {
        clusters.add(link);
    }

    public void addTriangle(TriangleLink link) {
        triangles.add(link);
    }

    public void keep(ClusterLink link) {
        kept = link;
    }

    public void mergeInto(ArrayList<ClusterLink> output) {
        if ( kept != null ) {
            output.add(kept);
        }
        output.addAll(clusters);
        for ( int i = 0; i < triangles.size(); i++ ) {
            final TriangleLink link = triangles.get(i);
            link.getReceiver().addLink(link);
        }
        triangles.clear();
    }
}
