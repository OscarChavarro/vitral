import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { GalerkinGeometryTable } from "../../hierarchicalModel/GalerkinGeometryTable.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import { ClusterNode } from "./ClusterNode.js";

/**
Cluster tree follows the scene hierarchy (the aggregate nodes of a
GalerkinGeometryTable, from a root node); the faces of the other nodes use
median splits.
*/
export class ClusterHierarchy {
    /// OWN: part of this object; released with it
    private readonly root: ClusterNode | null;
    private numberOfClusters: number;
    /// ARENA: nodes of the tree of `root`; released with it; null for a face without mesh
    private readonly patchNodes: (ClusterNode | null)[];

    /**
    @param geometriesRef the geometry table of the solve, or null for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (null for none)
    */
    /// BORROW: `geometriesRef`: valid during the call
    public constructor(
        geometriesRef: GalerkinGeometryTable | null,
        rootNode: number,
        faces: readonly (PatchMesh | null)[],
    ) {
        this.root = ClusterHierarchy.buildGeometry(geometriesRef, rootNode, faces);
        this.numberOfClusters = 0;
        this.patchNodes = [];
        for (let i = 0; i < faces.length; i++) {
            this.patchNodes.push(null);
        }
        if (this.root !== null) {
            this.root.finish();
            this.assignIds(this.root);
            this.root.updateRadiance();
        }
    }

    /// OWN (return): new subtree, or null; the caller owns it
    private static buildFaces(first: number, last: number, faces: readonly (PatchMesh | null)[]): ClusterNode | null {
        if (first > last) {
            return null;
        }
        if (first === last) {
            return faces[first] !== null && faces[first] !== undefined ? new ClusterNode(faces[first]!) : null;
        }
        const middle = first + Math.trunc((last - first) / 2);
        /// OWN: new subtree; ownership passes to the parent node or to the caller
        const left = ClusterHierarchy.buildFaces(first, middle, faces);
        /// OWN: new subtree; ownership passes to the parent node or to the caller
        const right = ClusterHierarchy.buildFaces(middle + 1, last, faces);
        if (left === null) {
            return right;
        }
        if (right === null) {
            return left;
        }
        /// OWN: returned to the caller
        const node = new ClusterNode();
        node.addChild(left);
        node.addChild(right);
        return node;
    }

    /// BORROW: `geometriesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static buildGeometry(
        geometriesRef: GalerkinGeometryTable | null,
        node: number,
        faces: readonly (PatchMesh | null)[],
    ): ClusterNode | null {
        if (geometriesRef === null || node < 0 || geometriesRef.getFirstFace(node) > geometriesRef.getLastFace(node)) {
            return null;
        }
        if (!geometriesRef.isAggregate(node)) {
            return ClusterHierarchy.buildFaces(
                geometriesRef.getFirstFace(node),
                geometriesRef.getLastFace(node),
                faces,
            );
        }
        /// OWN: returned to the caller
        const cluster = new ClusterNode();
        for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
            /// OWN: handed to `ClusterNode.addChild`
            const child = ClusterHierarchy.buildGeometry(geometriesRef, geometriesRef.getItem(node, i), faces);
            if (child !== null) {
                cluster.addChild(child);
            }
        }
        if (cluster.getNumberOfChildren() === 0) {
            return null;
        }
        return cluster;
    }

    /// ARENA: `nodeRef`: node of the tree of `root`; released with it
    private assignIds(nodeRef: ClusterNode): void {
        nodeRef.setId(this.numberOfClusters++);
        /// BORROW: result of `ClusterNode.getMesh`; valid in this function
        const meshRef = nodeRef.getMesh();
        if (meshRef !== null) {
            this.patchNodes[nodeRef.getFirstFace()] = nodeRef;
            meshRef.setClusterNode(nodeRef);
        }
        for (let i = 0; i < nodeRef.getNumberOfChildren(); i++) {
            this.assignIds(nodeRef.getChild(i));
        }
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public getRoot(): ClusterNode | null {
        return this.root;
    }

    public getNumberOfClusters(): number {
        return this.numberOfClusters;
    }

    public updateRadiance(): void {
        if (this.root !== null) {
            this.root.updateRadiance();
        }
    }

    /** See ClusterNode.markDiscontinuities; call once after the discontinuity location */
    public markDiscontinuities(): void {
        if (this.root !== null) {
            this.root.markDiscontinuities();
        }
    }

    public pushReceived(): void {
        if (this.root !== null) {
            this.root.pushReceived(new ColorRgb());
        }
    }

    public getReceivedForFace(faceIndex: number): ColorRgb {
        if (faceIndex < 0 || faceIndex >= this.patchNodes.length || this.patchNodes[faceIndex] === null) {
            return new ColorRgb();
        }
        return this.patchNodes[faceIndex]!.getAccumulatedReceived();
    }
}
