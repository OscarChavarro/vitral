import type { TriangleLink } from "../linking/TriangleLink.js";
import type { ClusterLink } from "./ClusterLink.js";

/** Private output of one cluster-link relink task, merged in input order. */
export class ClusterRelinkResult {
    private readonly clusters: ClusterLink[];
    private triangles: TriangleLink[];
    private kept: ClusterLink | null;

    public constructor() {
        this.clusters = [];
        this.triangles = [];
        this.kept = null;
    }

    public addCluster(link: ClusterLink): void {
        this.clusters.push(link);
    }

    public addTriangle(link: TriangleLink): void {
        this.triangles.push(link);
    }

    public keep(link: ClusterLink | null): void {
        this.kept = link;
    }

    public mergeInto(output: ClusterLink[]): void {
        if (this.kept !== null) {
            output.push(this.kept);
        }
        for (let i = 0; i < this.clusters.length; i++) {
            output.push(this.clusters[i]!);
        }
        for (let i = 0; i < this.triangles.length; i++) {
            const link = this.triangles[i]!;
            link.getReceiver().addLink(link);
        }
        this.triangles = [];
    }
}
