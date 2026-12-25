package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;

/**
Selected leaf boundary events ordered by ray parameter, then leaf order.
This is a list of visible surface events, not a solid classification.
*/
public class CsgRaySurfaceEvents {
    private final CsgRayLeafBatch leaves;
    private final ArrayList<CsgRayEventReference> events;
    private final CsgVersionStamp versions;

    public CsgRaySurfaceEvents() { leaves = new CsgRayLeafBatch(); events = new ArrayList<CsgRayEventReference>(8); versions = new CsgVersionStamp(); }

    public CsgRaySurfaceEvents(CsgRaySurfaceEvents other)
    { leaves = new CsgRayLeafBatch(other.leaves); events = new ArrayList<CsgRayEventReference>(other.events); versions = new CsgVersionStamp(other.versions); }

    public CsgRaySurfaceEvents assign(CsgRaySurfaceEvents other)
    {
        if (this!=other) {
            leaves.assign(other.leaves); versions.assign(other.versions); events.clear();
            for (int i=0;i<other.events.size();++i) events.add(other.events.get(i));
        }
        return this;
    }

    public void clear() { leaves.clear(); events.clear(); versions.clear(); }
    public CsgVersionStamp getVersions() { return versions; }
    public CsgRayLeafBatch getLeaves() { return leaves; }
    public long size() { return events.size(); }

    /// BORROW (return): element of a list of this object.
    public CsgRayEventReference get(long index)
    { return index>=0 && index<events.size() ? events.get((int)index) : null; }

    /** Parameter of event index, or NaN when out of range. */
    public double getT(long index)
    {
        /// BORROW: result of `CsgRaySurfaceEvents.get`; valid in this method.
        CsgRayEventReference referenceRef=get(index);
        if (referenceRef == null) return Double.NaN;
        /// BORROW: element of `leaves`; valid in this method.
        CsgRayLeaf leafRef=leaves.get(referenceRef.getLeafIndex());
        if (leafRef == null || referenceRef.getBoundaryIndex()<0 ||
            referenceRef.getBoundaryIndex()>=leafRef.getClassification().getBoundaries().size()) return Double.NaN;
        return leafRef.getClassification().getBoundaries().get((int)referenceRef.getBoundaryIndex()).getT();
    }

    /** Inserts keeping the (t, leaf, boundary) order. */
    public boolean add(CsgRayEventReference reference)
    {
        /// BORROW: element of `leaves`; valid in this method.
        CsgRayLeaf leafRef=leaves.get(reference.getLeafIndex());
        if (leafRef == null || reference.getBoundaryIndex()<0 ||
            reference.getBoundaryIndex()>=leafRef.getClassification().getBoundaries().size()) return false;
        final double t=leafRef.getClassification().getBoundaries().get((int)reference.getBoundaryIndex()).getT();
        int position=events.size();
        while (position>0) {
            /// BORROW: element of `events`; valid in this method.
            final CsgRayEventReference beforeRef=events.get(position-1);
            final double beforeT=getT(position-1);
            if (beforeT<t || (beforeT==t && (beforeRef.getLeafIndex()<reference.getLeafIndex() ||
                (beforeRef.getLeafIndex()==reference.getLeafIndex() && beforeRef.getBoundaryIndex()<reference.getBoundaryIndex())))) break;
            --position;
        }
        if (!events.add(reference)) return false;
        for (int i=events.size()-1;i>position;--i) events.set(i,events.get(i-1));
        events.set(position,reference);
        return true;
    }
}
