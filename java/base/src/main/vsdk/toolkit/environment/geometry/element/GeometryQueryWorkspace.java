package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;

/** Caller-owned, reusable per worker/query; never share during concurrent queries. */
public class GeometryQueryWorkspace {
    private final RaySolidClassification solid;
    private final GeometryBounds bounds;
    private final RayHit hit;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<RaySolidClassification> scratch;
    private long scratchDepth;

    public GeometryQueryWorkspace()
    {
        solid = new RaySolidClassification(); bounds = new GeometryBounds(); hit = new RayHit();
        scratch = new ArrayList<>(); scratchDepth = 0;
    }
    public RaySolidClassification solidResult() { return solid; }
    public GeometryBounds boundsResult() { return bounds; }
    public RayHit hitResult() { return hit; }
    /** Acquired references remain stable across pool growth; release in reverse order. */
    /// BORROW (return): local `resultRef`.
    public RaySolidClassification acquireSolidScratch()
    {
        if (scratchDepth == scratch.size()) {
            /// OWN: handed to list `scratch`, used only in this method.
            RaySolidClassification value = new RaySolidClassification();
            if (!scratch.add(value)) return null;
        }
        /// BORROW: element of `scratch`; valid in this method.
        RaySolidClassification resultRef = scratch.get((int)(scratchDepth++));
        resultRef.clear();
        return resultRef;
    }
    /// BORROW: `valueRef`: valid during the call.
    public boolean releaseSolidScratch(RaySolidClassification valueRef)
    {
        if (scratchDepth == 0 || valueRef != scratch.get((int)(scratchDepth - 1))) return false;
        valueRef.clear();
        scratchDepth--;
        return true;
    }
    public void clear()
    {
        solid.clear(); bounds.setUnsupported(); hit.clear();
        for (long i = 0; i < scratchDepth; i++) scratch.get((int)i).clear();
        scratchDepth = 0;
    }
}
