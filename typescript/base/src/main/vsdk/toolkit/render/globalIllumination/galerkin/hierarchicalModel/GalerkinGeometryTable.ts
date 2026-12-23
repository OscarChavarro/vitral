import { Logger } from "../../../../common/logging/Logger.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { GalerkinGeometryNodeKind } from "./GalerkinGeometryNodeKind.js";

/**
The geometry hierarchies of a Galerkin solve, as plain data: a table of nodes,
each one either an aggregate of other nodes (its children) or a primitive
holding a list of faces (face indices of the GalerkinFaceTable), see
GalerkinGeometryNodeKind. Every node has a bounding box, when it is bounded,
and the interval of the face indices below it (first > last when empty).

Two forests are described:
- the cluster hierarchy, whose root (getClusterRoot) gives the cluster
  elements of the solve and whose top-level nodes (the children of the root,
  or the root itself when it is a primitive) are the occluder candidates of a
  visibility test against the whole scene (getClusterWorld)
- the scene hierarchy (getSceneWorld), the geometries as the scene was
  modelled, whose primitives give the faces in modelling order to the
  initial linking without clusters

The caller fills the table before the solve (addNode, then setItems once per
node) and empties it after (clear); the solver only reads it.
*/
export class GalerkinGeometryTable {
    private readonly kind: GalerkinGeometryNodeKind[];
    private readonly bounded: boolean[];
    private readonly bounds: AxisAlignedBoundingBox[];
    private readonly firstFace: number[];
    private readonly lastFace: number[];
    private readonly firstItem: number[]; // Of the node in items
    private readonly numberOfItems: number[];
    private readonly items: number[]; // Children (aggregate) or faces (primitive) of every node, contiguous per node
    private readonly clusterWorld: number[];
    private readonly sceneWorld: number[];
    private clusterRoot: number;

    public constructor() {
        this.kind = [];
        this.bounded = [];
        this.bounds = [];
        this.firstFace = [];
        this.lastFace = [];
        this.firstItem = [];
        this.numberOfItems = [];
        this.items = [];
        this.clusterWorld = [];
        this.sceneWorld = [];
        this.clusterRoot = -1;
    }

    /** Adds a node without items and returns its index */
    public addNode(
        inKind: GalerkinGeometryNodeKind,
        inBounded: boolean,
        inBounds: AxisAlignedBoundingBox,
        inFirstFace: number,
        inLastFace: number,
    ): number {
        const node = this.kind.length;
        this.kind.push(inKind);
        this.bounded.push(inBounded);
        this.bounds.push(inBounds);
        this.firstFace.push(inFirstFace);
        this.lastFace.push(inLastFace);
        this.firstItem.push(this.items.length);
        this.numberOfItems.push(0);
        return node;
    }

    /** Sets the children (aggregate) or faces (primitive) of a node, once */
    public setItems(node: number, nodeItems: readonly number[]): void {
        if (this.numberOfItems[node] !== 0) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "setItems", "The items of a node are set once");
        }
        this.firstItem[node] = this.items.length;
        this.numberOfItems[node] = nodeItems.length;
        for (let i = 0; i < nodeItems.length; i++) {
            this.items.push(nodeItems[i]!);
        }
    }

    /**
    Sets the root of the cluster hierarchy; its top-level nodes are the children
    of the root, or the root itself when it is a primitive
    */
    public setClusterRoot(node: number): void {
        this.clusterRoot = node;
        this.clusterWorld.length = 0;
        if (node < 0) {
            return;
        }
        if (this.isAggregate(node)) {
            for (let i = 0; i < this.getNumberOfItems(node); i++) {
                this.clusterWorld.push(this.getItem(node, i));
            }
        } else {
            this.clusterWorld.push(node);
        }
    }

    public addToSceneWorld(node: number): void {
        this.sceneWorld.push(node);
    }

    /** Removes every node */
    public clear(): void {
        this.kind.length = 0;
        this.bounded.length = 0;
        this.bounds.length = 0;
        this.firstFace.length = 0;
        this.lastFace.length = 0;
        this.firstItem.length = 0;
        this.numberOfItems.length = 0;
        this.items.length = 0;
        this.clusterWorld.length = 0;
        this.sceneWorld.length = 0;
        this.clusterRoot = -1;
    }

    public getNumberOfNodes(): number {
        return this.kind.length;
    }

    public getKind(node: number): GalerkinGeometryNodeKind {
        return this.kind[node]!;
    }

    public isAggregate(node: number): boolean {
        return this.kind[node] === GalerkinGeometryNodeKind.AGGREGATE;
    }

    public isBounded(node: number): boolean {
        return this.bounded[node]!;
    }

    public getBounds(node: number): AxisAlignedBoundingBox {
        return this.bounds[node]!;
    }

    public getFirstFace(node: number): number {
        return this.firstFace[node]!;
    }

    public getLastFace(node: number): number {
        return this.lastFace[node]!;
    }

    public getNumberOfItems(node: number): number {
        return this.numberOfItems[node]!;
    }

    /** The k-th child (aggregate) or face (primitive) of the node */
    public getItem(node: number, k: number): number {
        return this.items[this.firstItem[node]! + k]!;
    }

    /** The root of the cluster hierarchy, or -1 */
    public getClusterRoot(): number {
        return this.clusterRoot;
    }

    /** The top-level nodes of the cluster hierarchy */
    public getClusterWorld(): readonly number[] {
        return this.clusterWorld;
    }

    /** The top-level nodes of the scene hierarchy */
    public getSceneWorld(): readonly number[] {
        return this.sceneWorld;
    }
}
