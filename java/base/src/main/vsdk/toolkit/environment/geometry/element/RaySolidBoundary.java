package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.environment.geometry.Geometry;

/**
Source compatibility: the boundary value is also valid for open surfaces.
cpp declares `typedef RayBoundary RaySolidBoundary`; Java has no type alias,
so this subclass adds nothing and RaySolidClassification stores RayBoundary.
*/
public class RaySolidBoundary extends RayBoundary {
    public RaySolidBoundary() { super(); }
    /// BORROW: `otherRef`: valid during the call.
    public RaySolidBoundary(RayBoundary otherRef) { super(otherRef); }
    /// BORROW: `geometryRef`: valid during the call.
    public RaySolidBoundary(double t, Geometry geometryRef) { super(t, geometryRef); }
    /// BORROW: `geometryRef`: valid during the call.
    public RaySolidBoundary(double t, Geometry geometryRef, boolean normalReversed) { super(t, geometryRef, normalReversed); }
    /// BORROW: `geometryRef`: valid during the call.
    public RaySolidBoundary(double t, Geometry geometryRef, boolean normalReversed, long surfaceIndex) { super(t, geometryRef, normalReversed, surfaceIndex); }
}
