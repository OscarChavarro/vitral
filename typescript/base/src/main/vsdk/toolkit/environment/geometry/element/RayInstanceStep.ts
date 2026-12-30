import type { Entity } from "../../../common/Entity.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";

// Identity is borrowed; transforms are owned snapshots from child to parent and back.
export class RayInstanceStep {
    /// BORROW: instance of the scene; valid while the scene lives
    private instanceRef: Entity | null;
    private childToParent: Matrix4x4d;
    private parentToChild: Matrix4x4d;
    public constructor();
    /// BORROW: `instanceRef`: kept in attribute `instanceRef`
    public constructor(instanceRef: Entity | null, childToParent: Matrix4x4d, parentToChild: Matrix4x4d);
    /** C++ copy constructor. */
    public constructor(other: RayInstanceStep);
    public constructor(value?: Entity | RayInstanceStep | null, forward?: Matrix4x4d, inverse?: Matrix4x4d) {
        if (value instanceof RayInstanceStep) {
            this.instanceRef = value.instanceRef;
            this.childToParent = value.childToParent;
            this.parentToChild = value.parentToChild;
            return;
        }
        this.instanceRef = value ?? null;
        this.childToParent = forward ?? new Matrix4x4d();
        this.parentToChild = inverse ?? new Matrix4x4d();
    }
    /** C++ copy assignment; matrices are immutable in this port. */
    public assign(other: RayInstanceStep): RayInstanceStep {
        this.instanceRef = other.instanceRef;
        this.childToParent = other.childToParent;
        this.parentToChild = other.parentToChild;
        return this;
    }

    /// BORROW (return): attribute `instanceRef`
    public getInstance(): Entity | null {
        return this.instanceRef;
    }

    public getChildToParent(): Matrix4x4d {
        return this.childToParent;
    }

    public getParentToChild(): Matrix4x4d {
        return this.parentToChild;
    }
}
