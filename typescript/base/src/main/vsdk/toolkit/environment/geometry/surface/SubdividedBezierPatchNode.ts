import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

// Node of the bounding sphere tree of an adaptively subdivided Bezier patch:
// a leaf holds the four corners of a flat piece, an interior node the indices
// of its two or four children in the tree's node list.
export class SubdividedBezierPatchNode {
    private leaf: boolean;
    private center: Vector3Dd;
    private radiusSquared: number;
    private corners: Vector3Dd[] = [new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()];
    private children: number[] = [-1, -1, -1, -1];
    private childCount: number;

    public constructor();
    /** cpp implicit copy constructor. */
    public constructor(other: SubdividedBezierPatchNode);
    public constructor(other?: SubdividedBezierPatchNode) {
        if (other !== undefined) {
            this.leaf = other.leaf;
            this.center = other.center;
            this.radiusSquared = other.radiusSquared;
            this.childCount = other.childCount;
            for (let i = 0; i < 4; i++) this.corners[i] = other.corners[i]!;
            for (let i = 0; i < 4; i++) this.children[i] = other.children[i]!;
            return;
        }
        this.leaf = true;
        this.center = new Vector3Dd();
        this.radiusSquared = 0;
        this.childCount = 0;
    }

    public isLeaf(): boolean {
        return this.leaf;
    }

    public setLeaf(value: boolean): void {
        this.leaf = value;
    }

    public getCenter(): Vector3Dd {
        return this.center;
    }

    public setCenter(value: Vector3Dd): void {
        this.center = value;
    }

    public getRadiusSquared(): number {
        return this.radiusSquared;
    }

    public setRadiusSquared(value: number): void {
        this.radiusSquared = value;
    }

    /// BORROW (return): attribute `corners`
    public getCorners(): Vector3Dd[] {
        return this.corners;
    }

    /// BORROW (return): attribute `children`
    public getChildren(): number[] {
        return this.children;
    }

    public getChildCount(): number {
        return this.childCount;
    }

    public setChildCount(value: number): void {
        this.childCount = value;
    }
}
