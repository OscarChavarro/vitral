import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import type { CsgOperandView } from "./CsgOperandView.js";

// Borrowed identity and owned child-to-parent and inverse snapshots.
export class CsgRayPlacement {
    private operand: CsgOperandView | null;
    private childToParent: Matrix4x4d;
    private parentToChild: Matrix4x4d;

    public constructor();
    public constructor(operand: CsgOperandView | null, forward: Matrix4x4d, inverse: Matrix4x4d);
    public constructor(value?: CsgOperandView | null, forward?: Matrix4x4d, inverse?: Matrix4x4d) {
        this.operand = value ?? null;
        this.childToParent = forward ?? new Matrix4x4d();
        this.parentToChild = inverse ?? new Matrix4x4d();
    }

    public getOperand(): CsgOperandView | null {
        return this.operand;
    }

    public getChildToParent(): Matrix4x4d {
        return this.childToParent;
    }

    public getParentToChild(): Matrix4x4d {
        return this.parentToChild;
    }
}
