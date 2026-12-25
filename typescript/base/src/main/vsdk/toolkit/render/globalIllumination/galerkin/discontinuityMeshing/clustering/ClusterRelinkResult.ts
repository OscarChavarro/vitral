import type { TriangleLink } from "../linking/TriangleLink.js";
import type { ClusterLink } from "./ClusterLink.js";

/** Private output of one cluster-link relink task, merged in input order. */
export class ClusterRelinkResult {
    private readonly clusters: ClusterLink[];
    /// OWN: given to their receivers by `mergeInto`; the ones left are released with this object
    private triangles: TriangleLink[];
    /// BORROW: link in the `clusterLinks` of the solver; valid until the results are merged
    private keptRef: ClusterLink | null;

    public constructor() {
        this.clusters = [];
        this.triangles = [];
        this.keptRef = null;
    }

    public addCluster(link: ClusterLink): void {
        this.clusters.push(link);
    }

    /// OWN: `link`: ownership passes to this result, until `mergeInto` gives it to its receiver
    public addTriangle(link: TriangleLink): void {
        this.triangles.push(link);
    }

    /// BORROW: `linkRef`: kept in attribute `keptRef`
    public keep(linkRef: ClusterLink | null): void {
        this.keptRef = linkRef;
    }

    /// BORROW: `outputRef`: valid during the call
    public mergeInto(outputRef: ClusterLink[]): void {
        if (this.keptRef !== null) {
            outputRef.push(this.keptRef);
        }
        for (let i = 0; i < this.clusters.length; i++) {
            outputRef.push(this.clusters[i]!);
        }
        for (let i = 0; i < this.triangles.length; i++) {
            /// BORROW: element of `triangles`; valid in this function
            const linkRef = this.triangles[i]!;
            linkRef.getReceiver().addLink(linkRef);
        }
        this.triangles = [];
    }
}
