import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Geometry } from "../../geometry/Geometry.js";
import { AffinePlacementStatus } from "../AffinePlacementStatus.js";
import type { CsgExpression } from "./CsgExpression.js";
import { CsgExpressionEquivalence } from "./CsgExpressionEquivalence.js";
import { CsgOperandView } from "./CsgOperandView.js";
import type { CsgOperation } from "./CsgOperation.js";

// An application-built ordered node. Operands are borrowed and must remain
// alive. addOperand rejects cycles visible through the current expression graph.
// A nested tree is identity-placed; evaluators and ownership are separate.
export class CsgTree extends CsgOperandView implements CsgExpression {
    private operation: CsgOperation;
    /// ARENA: operands of the CSG tree, in the `nodesRef` and `operands` tables of `CsgBody` or owned by the program
    /// that builds the tree
    private readonly operands: ArrayList<CsgOperandView>;
    private structureVersion: number;

    public constructor(value: CsgOperation) {
        super();
        this.operation = value;
        this.operands = new ArrayList<CsgOperandView>(4);
        this.structureVersion = 0;
    }

    public getOperation(): CsgOperation {
        return this.operation;
    }

    public getOperandCount(): number {
        return this.operands.size();
    }

    /// BORROW (return): element of `operands`
    public getOperand(index: number): CsgOperandView | null {
        return index < 0 || index >= this.operands.size() ? null : this.operands.get(index);
    }

    private canAttach(operand: CsgOperandView): boolean {
        /// BORROW: result of `CsgOperandView.getChildExpression`; valid in this function
        const childRef = operand.getChildExpression();
        if (childRef === null) return true;
        const pending = new ArrayList<CsgExpression>();
        const visited = new ArrayList<CsgExpression>();
        if (!pending.add(childRef)) return false;
        for (let i = 0; i < pending.size(); ++i) {
            /// BORROW: element of `pending`; valid in this function
            const currentRef = pending.get(i);
            if (currentRef === this) return false;
            let known = false;
            for (let j = 0; j < visited.size(); ++j) {
                if (visited.get(j) === currentRef) {
                    known = true;
                    break;
                }
            }
            if (known) continue;
            if (!visited.add(currentRef)) return false;
            for (let j = 0; j < currentRef.getOperandCount(); ++j) {
                /// BORROW: result of `CsgExpression.getOperand`; valid in this function
                const nestedRef = currentRef.getOperand(j);
                if (
                    nestedRef !== null &&
                    nestedRef.getChildExpression() !== null &&
                    !pending.add(nestedRef.getChildExpression()!)
                )
                    return false;
            }
        }
        return true;
    }

    public addOperand(operand: CsgOperandView): boolean {
        if (!this.canAttach(operand) || !this.operands.add(operand)) return false;
        ++this.structureVersion;
        return true;
    }

    // Replaces the operation (e.g. a De Morgan complement); a structure edit.
    public setOperation(value: CsgOperation): void {
        this.operation = value;
        ++this.structureVersion;
    }

    public queryStructureVersion(version: number[]): boolean {
        version[0] = this.structureVersion;
        return true;
    }

    public override queryModificationVersion(version: number[]): boolean {
        version[0] = this.structureVersion;
        return true;
    }

    /// BORROW (return): geometry of the viewed body, or null for a nested expression; valid while the operand lives
    public getGeometry(): Geometry | null {
        return null;
    }

    public getAffinePlacement(): Matrix4x4d {
        return Matrix4x4d.identityMatrix();
    }

    public override queryAffinePlacement(forward: Matrix4x4d[], inverse: Matrix4x4d[]): AffinePlacementStatus {
        forward[0] = Matrix4x4d.identityMatrix();
        inverse[0] = forward[0];
        return AffinePlacementStatus.Valid;
    }

    /// BORROW (return): nested expression, or null for a leaf; valid while the operand lives
    public override getChildExpression(): CsgExpression | null {
        return this;
    }

    public override isSameSolid(other: CsgOperandView): boolean {
        return CsgExpressionEquivalence.same(this, other);
    }

    public override isStructuralTraversalSafe(): boolean {
        return this.constructor === CsgTree;
    }
}
