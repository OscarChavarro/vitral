import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { GeometryBounds } from "./GeometryBounds.js";
import { RayHit } from "./RayHit.js";
import { RaySolidClassification } from "./RaySolidClassification.js";

// Caller-owned, reusable per worker/query; never share during concurrent queries.
export class GeometryQueryWorkspace {
    private readonly solid = new RaySolidClassification();
    private readonly bounds = new GeometryBounds();
    private readonly hit = new RayHit();
    /// OWN: elements are part of this object; released with it
    private readonly scratch = new ArrayList<RaySolidClassification>();
    private scratchDepth = 0;
    public solidResult(): RaySolidClassification {
        return this.solid;
    }
    public boundsResult(): GeometryBounds {
        return this.bounds;
    }
    public hitResult(): RayHit {
        return this.hit;
    }
    // Acquired references remain stable across pool growth; release in reverse order.
    /// BORROW (return): `resultRef`
    public acquireSolidScratch(): RaySolidClassification | null {
        if (this.scratchDepth === this.scratch.size()) {
            /// OWN: handed to list `scratch`
            const value = new RaySolidClassification();
            if (!this.scratch.add(value)) return null;
        }
        /// BORROW: element of `scratch`; valid in this function
        const resultRef = this.scratch.get(this.scratchDepth++);
        resultRef.clear();
        return resultRef;
    }
    /// BORROW: `valueRef`: valid during the call
    public releaseSolidScratch(valueRef: RaySolidClassification | null): boolean {
        if (this.scratchDepth === 0 || valueRef !== this.scratch.get(this.scratchDepth - 1)) return false;
        valueRef.clear();
        this.scratchDepth--;
        return true;
    }
    public clear(): void {
        this.solid.clear();
        this.bounds.setUnsupported();
        this.hit.clear();
        for (let i = 0; i < this.scratchDepth; i++) this.scratch.get(i).clear();
        this.scratchDepth = 0;
    }
}
