import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import { ClusterNode } from "./ClusterNode.js";

/** A borrowed cluster or triangle endpoint in a directed transport pair. Immutable. */
export class ClusterEndpoint {
    /// ARENA: node of the `ClusterHierarchy` of the solver; released with the hierarchy
    private readonly clusterRef: ClusterNode | null;
    /// ARENA: element of the tree of its `PatchMesh`; released with the patch mesh
    private readonly triangleRef: TriangleElement | null;

    /// ARENA: `valueRef`: node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public constructor(valueRef: ClusterNode | TriangleElement | null = null) {
        if (valueRef instanceof ClusterNode) {
            this.clusterRef = valueRef;
            this.triangleRef = null;
        } else {
            this.clusterRef = null;
            this.triangleRef = valueRef;
        }
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public getCluster(): ClusterNode | null {
        return this.clusterRef;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public getTriangle(): TriangleElement | null {
        return this.triangleRef;
    }

    public getFirstFace(): number {
        return this.clusterRef !== null ? this.clusterRef.getFirstFace() : this.triangleRef!.getMesh().getFaceIndex();
    }

    public getLastFace(): number {
        return this.clusterRef !== null ? this.clusterRef.getLastFace() : this.triangleRef!.getMesh().getFaceIndex();
    }

    public getNumberOfChildren(): number {
        if (this.triangleRef !== null) {
            return this.triangleRef.getNumberOfChildren();
        }
        /// BORROW: result of `ClusterNode.getMesh`; valid in this function
        const meshRef = this.clusterRef!.getMesh();
        if (meshRef !== null) {
            return meshRef.getNumberOfRoots();
        }
        return this.clusterRef!.getNumberOfChildren();
    }

    public getChild(index: number): ClusterEndpoint {
        if (this.triangleRef !== null) {
            return new ClusterEndpoint(this.triangleRef.getChild(index));
        }
        /// BORROW: result of `ClusterNode.getMesh`; valid in this function
        const meshRef = this.clusterRef!.getMesh();
        if (meshRef !== null) {
            return new ClusterEndpoint(meshRef.getRoot(index));
        }
        return new ClusterEndpoint(this.clusterRef!.getChild(index));
    }
}
