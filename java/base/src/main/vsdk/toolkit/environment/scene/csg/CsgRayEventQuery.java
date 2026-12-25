package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;

/**
Stable exact-t grouping; nearby values are not asserted coincident. References
are valid only with the unchanged leaf batch used for this query.
*/
public class CsgRayEventQuery {
    public static RaySolidQueryStatus group(CsgRayLeafBatch leaves, CsgRayEventBatch result) {
    result.clear();
    ArrayList<CsgRayEventCursor> cursors = new ArrayList<CsgRayEventCursor>((int)(leaves.size()>0 ? leaves.size() : 1));
    final RaySolidQueryStatus status=validate(leaves,cursors);
    if (status!=RaySolidQueryStatus.Supported) return status;
    CsgRayEventBatch candidate = new CsgRayEventBatch();
    ArrayList<CsgRayEventReference> references = new ArrayList<CsgRayEventReference>(8);
    double[] t = {0};
    while (nextGroup(leaves,cursors,t,references)) {
        CsgRayEventGroup group = new CsgRayEventGroup(t[0]);
        for (long k=0;k<references.size();++k)
            if (!group.add(references.get((int)(k)))) return RaySolidQueryStatus.Indeterminate;
        if (!candidate.add(group)) return RaySolidQueryStatus.Indeterminate;
    }
    result.assign(candidate);
    return RaySolidQueryStatus.Supported;
}

    // Streaming form over caller storage. validate checks every leaf and
    // resets one cursor per leaf; nextGroup then fills group with the next
    // exactly equal parameter's references in leaf order, or returns false
    // when every boundary has been consumed.
    public static RaySolidQueryStatus validate(CsgRayLeafBatch leaves, ArrayList<CsgRayEventCursor> cursors) {
    cursors.clear();
    for (long i=0;i<leaves.size();++i) {
        final RaySolidClassification c =leaves.get(i).getClassification();
        if (c.getInsideSegments().size()!=c.getBoundaries().size()+1) return RaySolidQueryStatus.Indeterminate;
        for (long j=0;j<c.getBoundaries().size();++j) {
            if (c.getBoundaries().get((int)(j)).getGeometry() == null || !Double.isFinite(c.getBoundaries().get((int)(j)).getT()) ||
                (j>0 && c.getBoundaries().get((int)(j)).getT()<c.getBoundaries().get((int)(j-1)).getT()) || c.getInsideSegments().get((int)(j)).booleanValue()==c.getInsideSegments().get((int)(j+1)).booleanValue())
                return RaySolidQueryStatus.Indeterminate;
        }
        if (!cursors.add(new CsgRayEventCursor())) return RaySolidQueryStatus.Indeterminate;
    }
    return RaySolidQueryStatus.Supported;
}

    public static boolean nextGroup(CsgRayLeafBatch leaves, ArrayList<CsgRayEventCursor> cursors, double[] t, ArrayList<CsgRayEventReference> group) {
    group.clear();
    boolean found=false;
    for (long i=0;i<leaves.size() && i<cursors.size();++i) {
        final RaySolidClassification c =leaves.get(i).getClassification();
        if (cursors.get((int)(i)).getIndex()<c.getBoundaries().size() && (!found || c.getBoundaries().get((int)(cursors.get((int)(i)).getIndex())).getT()<t[0])) {
            t[0]=c.getBoundaries().get((int)(cursors.get((int)(i)).getIndex())).getT(); found=true;
        }
    }
    if (!found) return false;
    for (long i=0;i<leaves.size() && i<cursors.size();++i) {
        final RaySolidClassification c =leaves.get(i).getClassification();
        while (cursors.get((int)(i)).getIndex()<c.getBoundaries().size() && c.getBoundaries().get((int)(cursors.get((int)(i)).getIndex())).getT()==t[0]) {
            if (!group.add(new CsgRayEventReference(i,cursors.get((int)(i)).getIndex()))) { group.clear(); return false; }
            cursors.get((int)(i)).setIndex(cursors.get((int)(i)).getIndex() + 1);
        }
    }
    return true;
}
}

