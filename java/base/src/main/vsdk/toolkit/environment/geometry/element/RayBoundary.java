package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.environment.geometry.Geometry;

/** Mathematical provenance only. Scene resolves appearance from the borrowed leaf. */
public class RayBoundary {
    private double t;
    /// BORROW: geometry of the scene that was hit; valid while the scene lives.
    private Geometry geometryRef;
    private boolean normalReversed;
    /** Face/element within the leaf geometry, or -1 when not applicable. */
    private long surfaceIndex;
    // Ordered from the leaf instance outward. Values are snapshots, identities borrowed.
    private final RayInstancePath path;

    public RayInstancePath getProvenance() { return path; }
    public boolean appendInstance(RayInstanceStep step) { return path.appendInstance(step); }
    public long getInstanceCount() { return path.getInstanceCount(); }
    public boolean getInstance(long index, RayInstanceStep result) { return path.getInstance(index, result); }
    public void clearInstances() { path.clearInstances(); }

    public RayBoundary() { t = 0; geometryRef = null; normalReversed = false; surfaceIndex = -1; path = new RayInstancePath(); }
    public RayBoundary(RayBoundary other)
    {
        t = other.t; geometryRef = other.geometryRef; normalReversed = other.normalReversed;
        surfaceIndex = other.surfaceIndex; path = new RayInstancePath(other.path);
    }
    /** cpp copy assignment. */
    public RayBoundary assign(RayBoundary other)
    {
        if (this != other) { t = other.t; geometryRef = other.geometryRef; normalReversed = other.normalReversed; surfaceIndex = other.surfaceIndex; path.assign(other.path); }
        return this;
    }
    /// BORROW: `geometryRef`: kept in attribute `geometryRef` (see its owner).
    public RayBoundary(double t, Geometry geometryRef) { this(t, geometryRef, false, -1); }
    /// BORROW: `geometryRef`: kept in attribute `geometryRef` (see its owner).
    public RayBoundary(double t, Geometry geometryRef, boolean normalReversed) { this(t, geometryRef, normalReversed, -1); }
    /// BORROW: `leafRef`: kept in attribute `geometryRef` (see its owner).
    public RayBoundary(double value, Geometry leafRef, boolean reversed, long index)
    { t = value; geometryRef = leafRef; normalReversed = reversed; surfaceIndex = index; path = new RayInstancePath(); }

    public double getT() { return t; }
    public void setT(double value) { t = value; }
    /// BORROW (return): attribute `geometryRef`.
    public Geometry getGeometry() { return geometryRef; }
    /// BORROW: `valueRef`: kept in attribute `geometryRef` (see its owner).
    public void setGeometry(Geometry valueRef) { geometryRef = valueRef; }
    public boolean isNormalReversed() { return normalReversed; }
    public void setNormalReversed(boolean value) { normalReversed = value; }
    public long getSurfaceIndex() { return surfaceIndex; }
    public void setSurfaceIndex(long value) { surfaceIndex = value; }
}
