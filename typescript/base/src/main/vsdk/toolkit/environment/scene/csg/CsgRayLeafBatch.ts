import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { CsgRayLeaf } from "./CsgRayLeaf.js";

// Borrowed leaf identities; owns snapshots of the classifications and paths.
// Leaves are pooled: clear keeps them, and acquire reuses their storage, so a
// batch reused across queries stops allocating once it has reached its size.
export class CsgRayLeafBatch {
    /// OWN: elements are part of this object; released with it
    private readonly pool: ArrayList<CsgRayLeaf>;
    private count: number;

    public constructor();
    /** C++ copy constructor. */
    public constructor(other: CsgRayLeafBatch);
    public constructor(other?: CsgRayLeafBatch) {
        this.pool = new ArrayList<CsgRayLeaf>(4);
        this.count = 0;
        if (other !== undefined) this.assign(other);
    }

    /** C++ copy assignment. */
    public assign(other: CsgRayLeafBatch): CsgRayLeafBatch {
        if (this !== other) {
            this.clear();
            for (let i = 0; i < other.count; ++i) this.add(other.pool.get(i));
        }
        return this;
    }

    public clear(): void {
        this.count = 0;
    }

    // Appends an empty leaf, or returns null when storage is exhausted.
    /// BORROW (return): leaf of `pool`, or null; reused after `clear`; released with this batch
    public acquire(): CsgRayLeaf | null {
        if (this.count === this.pool.size()) {
            /// OWN: handed to list `pool`
            const leaf = new CsgRayLeaf();
            if (!this.pool.add(leaf)) return null;
        }
        /// OWN: returned to the caller
        const leaf = this.pool.get(this.count++);
        leaf.reset();
        return leaf;
    }

    public add(leaf: CsgRayLeaf): boolean {
        /// BORROW: result of `CsgRayLeafBatch.acquire`; valid in this function
        const slotRef = this.acquire();
        if (slotRef === null) return false;
        slotRef.assign(leaf);
        return true;
    }

    public size(): number {
        return this.count;
    }

    /// BORROW (return): element of `pool`
    public get(index: number): CsgRayLeaf | null {
        return index >= 0 && index < this.count ? this.pool.get(index) : null;
    }
}
