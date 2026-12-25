package vsdk.toolkit.environment.scene.csg;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;

/** Borrowed identity and owned child-to-parent and inverse snapshots. */
public class CsgRayPlacement {
    private CsgOperandView operand;
    private Matrix4x4d childToParent;
    private Matrix4x4d parentToChild;

    public CsgRayPlacement() { operand = null; childToParent = new Matrix4x4d(); parentToChild = new Matrix4x4d(); }

    public CsgRayPlacement(CsgOperandView value, Matrix4x4d forward, Matrix4x4d inverse)
    { operand = value; childToParent = forward; parentToChild = inverse; }

    public CsgOperandView getOperand() { return operand; }
    public Matrix4x4d getChildToParent() { return childToParent; }
    public Matrix4x4d getParentToChild() { return parentToChild; }
}
