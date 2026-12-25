#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayEventCursor.h"

RaySolidQueryStatus::Value CsgRayEventQuery::validate(const CsgRayLeafBatch& leaves, ArrayList<CsgRayEventCursor>& cursors)
{
    cursors.clear();
    for (long int i=0;i<leaves.size();++i) {
        const RaySolidClassification& c=leaves.get(i)->getClassification();
        if (c.getInsideSegments().size()!=c.getBoundaries().size()+1) return RaySolidQueryStatus::Indeterminate;
        for (long int j=0;j<c.getBoundaries().size();++j) {
            if (!c.getBoundaries().get(j).getGeometry() || !Double::isFinite(c.getBoundaries().get(j).getT()) ||
                (j>0 && c.getBoundaries().get(j).getT()<c.getBoundaries().get(j-1).getT()) || c.getInsideSegments().get(j)==c.getInsideSegments().get(j+1))
                return RaySolidQueryStatus::Indeterminate;
        }
        if (!cursors.add(CsgRayEventCursor())) return RaySolidQueryStatus::Indeterminate;
    }
    return RaySolidQueryStatus::Supported;
}

BOOLEAN CsgRayEventQuery::nextGroup(const CsgRayLeafBatch& leaves, ArrayList<CsgRayEventCursor>& cursors,
    double& t, ArrayList<CsgRayEventReference>& group)
{ long int i;
    group.clear();
    BOOLEAN found=FALSE;
    for (i =0;i<leaves.size() && i<cursors.size();++i) {
        const RaySolidClassification& c=leaves.get(i)->getClassification();
        if (cursors.get(i).getIndex()<c.getBoundaries().size() && (!found || c.getBoundaries().get(cursors.get(i).getIndex()).getT()<t)) {
            t=c.getBoundaries().get(cursors.get(i).getIndex()).getT(); found=TRUE;
        }
    }
    if (!found) return FALSE;
    for (i =0;i<leaves.size() && i<cursors.size();++i) {
        const RaySolidClassification& c=leaves.get(i)->getClassification();
        while (cursors.get(i).getIndex()<c.getBoundaries().size() && c.getBoundaries().get(cursors.get(i).getIndex()).getT()==t) {
            if (!group.add(CsgRayEventReference(i,cursors.get(i).getIndex()))) { group.clear(); return FALSE; }
            cursors.get(i).setIndex(cursors.get(i).getIndex() + 1);
        }
    }
    return TRUE;
}

RaySolidQueryStatus::Value CsgRayEventQuery::group(const CsgRayLeafBatch& leaves, CsgRayEventBatch& result)
{
    result.clear();
    ArrayList<CsgRayEventCursor> cursors(leaves.size()>0 ? leaves.size() : 1);
    const RaySolidQueryStatus::Value status=validate(leaves,cursors);
    if (status!=RaySolidQueryStatus::Supported) return status;
    CsgRayEventBatch candidate;
    ArrayList<CsgRayEventReference> references(8);
    double t=0;
    while (nextGroup(leaves,cursors,t,references)) {
        CsgRayEventGroup group(t);
        for (long int k=0;k<references.size();++k)
            if (!group.add(references.get(k))) return RaySolidQueryStatus::Indeterminate;
        if (!candidate.add(group)) return RaySolidQueryStatus::Indeterminate;
    }
    result=candidate;
    return RaySolidQueryStatus::Supported;
}
