// Indexes into the input leaf batch and that leaf's boundary array.
export class CsgRayEventReference {
    private leafIndex: number;
    private boundaryIndex: number;

    public constructor();
    public constructor(leaf: number, boundary: number);
    /** C++ copy constructor. */
    public constructor(other: CsgRayEventReference);
    public constructor(leaf?: number | CsgRayEventReference, boundary?: number) {
        if (leaf instanceof CsgRayEventReference) {
            this.leafIndex = leaf.leafIndex;
            this.boundaryIndex = leaf.boundaryIndex;
        } else {
            this.leafIndex = leaf ?? -1;
            this.boundaryIndex = boundary ?? -1;
        }
    }

    public getLeafIndex(): number {
        return this.leafIndex;
    }

    public getBoundaryIndex(): number {
        return this.boundaryIndex;
    }
}
