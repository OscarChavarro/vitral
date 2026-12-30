package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

/**
Identity is borrowed; transforms are owned snapshots from child to parent and
back.
*/
public class RayInstanceStep {
    /// BORROW: instance of the scene; valid while the scene lives.
    private Entity instanceRef;
    private Matrix4x4d childToParent;
    private Matrix4x4d parentToChild;

    public RayInstanceStep() { instanceRef = null; childToParent = new Matrix4x4d(); parentToChild = new Matrix4x4d(); }
    /// BORROW: `valueRef`: kept in attribute `instanceRef` (see its owner).
    public RayInstanceStep(Entity valueRef, Matrix4x4d forward, Matrix4x4d inverse)
    { instanceRef = valueRef; childToParent = forward; parentToChild = inverse; }
    /** Copy constructor (cpp value copy). */
    public RayInstanceStep(RayInstanceStep other)
    { instanceRef = other.instanceRef; childToParent = other.childToParent; parentToChild = other.parentToChild; }
    /** cpp copy assignment. */
    public RayInstanceStep assign(RayInstanceStep other)
    {
        if (this != other) { instanceRef = other.instanceRef; childToParent = other.childToParent; parentToChild = other.parentToChild; }
        return this;
    }

    /// BORROW (return): attribute `instanceRef`.
    public Entity getInstance()
    {
        return instanceRef;
    }

    public Matrix4x4d getChildToParent()
    {
        return childToParent;
    }

    public Matrix4x4d getParentToChild()
    {
        return parentToChild;
    }
}
