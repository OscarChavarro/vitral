package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;

/** Private output of one cluster-link relink task, merged in input order. */
public final class ClusterRelinkResult {
    private final ArrayList<ClusterLink> clusters;
    /// OWN: given to their receivers by `mergeInto`; the ones left are released with this object.
    private final ArrayList<TriangleLink> triangles;
    /// BORROW: link in the `clusterLinks` of the solver; valid until the results are merged.
    private ClusterLink keptRef;

    public ClusterRelinkResult() {
        clusters = new ArrayList<>();
        triangles = new ArrayList<>();
        keptRef = null;
    }

    public void addCluster(ClusterLink link) {
        clusters.add(link);
    }

    /// OWN: `link`: ownership passes to this result, until `mergeInto` gives it to its receiver.
    public void addTriangle(TriangleLink link) {
        triangles.add(link);
    }

    /// BORROW: `linkRef`: kept in attribute `keptRef` (see its owner).
    public void keep(ClusterLink linkRef) {
        keptRef = linkRef;
    }

    /// BORROW: `outputRef`: valid during the call.
    public void mergeInto(ArrayList<ClusterLink> outputRef) {
        if ( keptRef != null ) {
            outputRef.add(keptRef);
        }
        outputRef.addAll(clusters);
        for ( int i = 0; i < triangles.size(); i++ ) {
            /// BORROW: element of `triangles`; valid in this method.
            final TriangleLink linkRef = triangles.get(i);
            linkRef.getReceiver().addLink(linkRef);
        }
        triangles.clear();
    }
}
