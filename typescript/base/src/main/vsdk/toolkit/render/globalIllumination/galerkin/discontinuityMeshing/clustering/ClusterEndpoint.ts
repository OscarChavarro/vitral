import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import { ClusterNode } from "./ClusterNode.js";

/** A borrowed cluster or triangle endpoint in a directed transport pair. Immutable. */
export class ClusterEndpoint {
    private readonly cluster: ClusterNode | null;
    private readonly triangle: TriangleElement | null;

    public constructor(value: ClusterNode | TriangleElement | null = null) {
        if (value instanceof ClusterNode) {
            this.cluster = value;
            this.triangle = null;
        } else {
            this.cluster = null;
            this.triangle = value;
        }
    }

    public getCluster(): ClusterNode | null {
        return this.cluster;
    }

    public getTriangle(): TriangleElement | null {
        return this.triangle;
    }

    public getFirstFace(): number {
        return this.cluster !== null ? this.cluster.getFirstFace() : this.triangle!.getMesh().getFaceIndex();
    }

    public getLastFace(): number {
        return this.cluster !== null ? this.cluster.getLastFace() : this.triangle!.getMesh().getFaceIndex();
    }

    public getNumberOfChildren(): number {
        if (this.triangle !== null) {
            return this.triangle.getNumberOfChildren();
        }
        const mesh = this.cluster!.getMesh();
        if (mesh !== null) {
            return mesh.getNumberOfRoots();
        }
        return this.cluster!.getNumberOfChildren();
    }

    public getChild(index: number): ClusterEndpoint {
        if (this.triangle !== null) {
            return new ClusterEndpoint(this.triangle.getChild(index));
        }
        const mesh = this.cluster!.getMesh();
        if (mesh !== null) {
            return new ClusterEndpoint(mesh.getRoot(index));
        }
        return new ClusterEndpoint(this.cluster!.getChild(index));
    }
}
