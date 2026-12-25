package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.common.Entity;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;

/**
Identity is borrowed; transforms are owned snapshots from child to parent and
back.
*/
public class RayInstanceStep {
    private Entity instance;
    private Matrix4x4d childToParent;
    private Matrix4x4d parentToChild;

    public RayInstanceStep() { instance = null; childToParent = new Matrix4x4d(); parentToChild = new Matrix4x4d(); }
    public RayInstanceStep(Entity value, Matrix4x4d forward, Matrix4x4d inverse)
    { instance = value; childToParent = forward; parentToChild = inverse; }
    /** Copy constructor (cpp value copy). */
    public RayInstanceStep(RayInstanceStep other)
    { instance = other.instance; childToParent = other.childToParent; parentToChild = other.parentToChild; }
    /** cpp copy assignment. */
    public RayInstanceStep assign(RayInstanceStep other)
    {
        if (this != other) { instance = other.instance; childToParent = other.childToParent; parentToChild = other.parentToChild; }
        return this;
    }

    public Entity getInstance()
    {
        return instance;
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
