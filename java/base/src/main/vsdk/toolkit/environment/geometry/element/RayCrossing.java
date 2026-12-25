package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.material.Material;

/** Leaf identity and optional instance/material attribution; references are borrowed. */
public class RayCrossing extends RayBoundary {
    private RayCrossingKind kind;
    /// BORROW: body of the scene that was hit; valid while the scene lives.
    private RayCrossingBody bodyRef;
    /// BORROW: material of the body that was hit; valid while the scene lives.
    private Material materialRef;

    /// BORROW: `geometryRef`: kept in attribute `geometryRef` (see its owner).
    public RayCrossing(double t, Geometry geometryRef, RayCrossingKind kind)
    { super(t, geometryRef); this.kind = kind; bodyRef = null; materialRef = null; }
    public RayCrossing(RayCrossing other)
    { super(other); kind = other.kind; bodyRef = other.bodyRef; materialRef = other.materialRef; }
    public RayCrossing assign(RayCrossing other)
    {
        if (this != other) { super.assign(other); kind = other.kind; bodyRef = other.bodyRef; materialRef = other.materialRef; }
        return this;
    }

    public RayCrossingKind getKind()
    {
        return kind;
    }

    /// BORROW (return): attribute `bodyRef`.
    public RayCrossingBody getBody()
    {
        return bodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `bodyRef` (see its owner).
    public void setBody(RayCrossingBody valueRef)
    {
        bodyRef = valueRef;
    }

    /// BORROW (return): attribute `materialRef`.
    public Material getMaterial()
    {
        return materialRef;
    }

    /// BORROW: `valueRef`: kept in attribute `materialRef` (see its owner).
    public void setMaterial(Material valueRef)
    {
        materialRef = valueRef;
    }
}
