import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import type { CsgOperandView } from "./CsgOperandView.js";

// Borrowed identity and owned child-to-parent and inverse snapshots.
export class CsgRayPlacement {
    /// BORROW: operand of the classified CSG expression, which must outlive this placement
    private operandRef: CsgOperandView | null;
    private childToParent: Matrix4x4d;
    private parentToChild: Matrix4x4d;

    public constructor();
    /// BORROW: `operandRef`: kept in attribute `operandRef`
    public constructor(operandRef: CsgOperandView | null, forward: Matrix4x4d, inverse: Matrix4x4d);
    public constructor(value?: CsgOperandView | null, forward?: Matrix4x4d, inverse?: Matrix4x4d) {
        this.operandRef = value ?? null;
        this.childToParent = forward ?? new Matrix4x4d();
        this.parentToChild = inverse ?? new Matrix4x4d();
    }

    /// BORROW (return): attribute `operandRef`
    public getOperand(): CsgOperandView | null {
        return this.operandRef;
    }

    public getChildToParent(): Matrix4x4d {
        return this.childToParent;
    }

    public getParentToChild(): Matrix4x4d {
        return this.parentToChild;
    }
}
