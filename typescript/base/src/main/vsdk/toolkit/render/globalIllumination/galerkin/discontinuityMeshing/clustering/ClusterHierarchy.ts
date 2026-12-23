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
    private readonly root: ClusterNode | null;
    private numberOfClusters: number;
    private readonly patchNodes: (ClusterNode | null)[];

    /**
    @param geometries the geometry table of the solve, or null for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (null for none)
    */
    public constructor(
        geometries: GalerkinGeometryTable | null,
        rootNode: number,
        faces: readonly (PatchMesh | null)[],
    ) {
        this.root = ClusterHierarchy.buildGeometry(geometries, rootNode, faces);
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

    private static buildFaces(first: number, last: number, faces: readonly (PatchMesh | null)[]): ClusterNode | null {
        if (first > last) {
            return null;
        }
        if (first === last) {
            return faces[first] !== null && faces[first] !== undefined ? new ClusterNode(faces[first]!) : null;
        }
        const middle = first + Math.trunc((last - first) / 2);
        const left = ClusterHierarchy.buildFaces(first, middle, faces);
        const right = ClusterHierarchy.buildFaces(middle + 1, last, faces);
        if (left === null) {
            return right;
        }
        if (right === null) {
            return left;
        }
        const node = new ClusterNode();
        node.addChild(left);
        node.addChild(right);
        return node;
    }

    private static buildGeometry(
        geometries: GalerkinGeometryTable | null,
        node: number,
        faces: readonly (PatchMesh | null)[],
    ): ClusterNode | null {
        if (geometries === null || node < 0 || geometries.getFirstFace(node) > geometries.getLastFace(node)) {
            return null;
        }
        if (!geometries.isAggregate(node)) {
            return ClusterHierarchy.buildFaces(geometries.getFirstFace(node), geometries.getLastFace(node), faces);
        }
        const cluster = new ClusterNode();
        for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
            const child = ClusterHierarchy.buildGeometry(geometries, geometries.getItem(node, i), faces);
            if (child !== null) {
                cluster.addChild(child);
            }
        }
        if (cluster.getNumberOfChildren() === 0) {
            return null;
        }
        return cluster;
    }

    private assignIds(node: ClusterNode): void {
        node.setId(this.numberOfClusters++);
        const mesh = node.getMesh();
        if (mesh !== null) {
            this.patchNodes[node.getFirstFace()] = node;
            mesh.setClusterNode(node);
        }
        for (let i = 0; i < node.getNumberOfChildren(); i++) {
            this.assignIds(node.getChild(i));
        }
    }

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
