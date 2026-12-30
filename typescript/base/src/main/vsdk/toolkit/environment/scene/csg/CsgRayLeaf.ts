import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { RaySolidClassification } from "../../geometry/element/RaySolidClassification.js";
import type { CsgOperandView } from "./CsgOperandView.js";
import { CsgPointWitness } from "./CsgPointWitness.js";
import { CsgRayPlacement } from "./CsgRayPlacement.js";

// Raw leaf membership in its parent ray's affine parameter; the path carries
// the difference parity. Boundary normals are oriented for that parity.
export class CsgRayLeaf {
    private readonly path: CsgPointWitness;
    private readonly classification: RaySolidClassification;
    private readonly placements: ArrayList<CsgRayPlacement>;

    public constructor();
    /** C++ copy constructor. */
    public constructor(other: CsgRayLeaf);
    public constructor(other?: CsgRayLeaf) {
        this.path = new CsgPointWitness();
        this.classification = new RaySolidClassification();
        this.placements = new ArrayList<CsgRayPlacement>(4);
        if (other !== undefined) this.assign(other);
    }

    /** C++ copy assignment. */
    /// BORROW: `otherRef`: valid during the call
    /// BORROW (return): this object
    public assign(otherRef: CsgRayLeaf): CsgRayLeaf {
        if (this !== otherRef) {
            this.path.assign(otherRef.path);
            this.classification.assign(otherRef.classification);
            this.placements.clear();
            for (let i = 0; i < otherRef.placements.size(); ++i) {
                /// BORROW: element of `otherRef.placements`; valid in this function
                const placementRef = otherRef.placements.get(i);
                this.placements.add(
                    new CsgRayPlacement(
                        placementRef.getOperand(),
                        placementRef.getChildToParent(),
                        placementRef.getParentToChild(),
                    ),
                );
            }
        }
        return this;
    }

    // Empties the leaf and keeps its storage for reuse.
    public reset(): void {
        this.path.clear();
        this.classification.clear();
        this.placements.clear();
    }

    public getPath(): CsgPointWitness {
        return this.path;
    }

    public getClassification(): RaySolidClassification {
        return this.classification;
    }

    /// BORROW: `operandRef`: operand of the classified CSG expression, kept in `path`; the expression must outlive this
    /// leaf
    public prependOperand(operandRef: CsgOperandView | null): boolean {
        return this.path.prepend(operandRef);
    }

    // Parent placements are ordered from the leaf outwards.
    /// BORROW: `operandRef`: kept in attribute `operandRef`
    public appendPlacement(operandRef: CsgOperandView | null, forward: Matrix4x4d, inverse: Matrix4x4d): boolean {
        return operandRef !== null && this.placements.add(new CsgRayPlacement(operandRef, forward, inverse));
    }

    public getPlacementCount(): number {
        return this.placements.size();
    }

    /// BORROW (return): element of `placements`
    public getPlacement(index: number): CsgRayPlacement | null {
        return index >= 0 && index < this.placements.size() ? this.placements.get(index) : null;
    }

    public reverseOrientation(): void {
        this.path.reverseOrientation();
        for (let i = 0; i < this.classification.getBoundaries().size(); ++i)
            this.classification
                .getBoundaries()
                .get(i)
                .setNormalReversed(!this.classification.getBoundaries().get(i).isNormalReversed());
    }
}
