package vsdk.toolkit.environment.scene.csg;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

/** Borrowed identity and owned child-to-parent and inverse snapshots. */
public class CsgRayPlacement {
    /// BORROW: operand of the classified CSG expression, which must outlive this placement.
    private CsgOperandView operandRef;
    private Matrix4x4d childToParent;
    private Matrix4x4d parentToChild;

    public CsgRayPlacement() { operandRef = null; childToParent = new Matrix4x4d(); parentToChild = new Matrix4x4d(); }

    /// BORROW: `valueRef`: kept in attribute `operandRef` (see its owner).
    public CsgRayPlacement(CsgOperandView valueRef, Matrix4x4d forward, Matrix4x4d inverse)
    { operandRef = valueRef; childToParent = forward; parentToChild = inverse; }

    /// BORROW (return): attribute `operandRef`.
    public CsgOperandView getOperand() { return operandRef; }
    public Matrix4x4d getChildToParent() { return childToParent; }
    public Matrix4x4d getParentToChild() { return parentToChild; }
}
