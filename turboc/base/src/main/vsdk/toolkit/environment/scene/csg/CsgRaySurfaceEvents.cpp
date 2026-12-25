#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
CsgRaySurfaceEvents::CsgRaySurfaceEvents() : events(8) {}
CsgRaySurfaceEvents::CsgRaySurfaceEvents(const CsgRaySurfaceEvents& other)
    : leaves(other.leaves), events(other.events), versions(other.versions) {}
CsgRaySurfaceEvents& CsgRaySurfaceEvents::operator=(const CsgRaySurfaceEvents& other)
{
    if (this!=&other) {
        leaves=other.leaves; versions=other.versions; events.clear();
        for (long int i=0;i<other.events.size();++i) events.add(other.events.get(i));
    }
    return *this;
}
CsgRaySurfaceEvents::~CsgRaySurfaceEvents() {}
void CsgRaySurfaceEvents::clear() { leaves.clear(); events.clear(); versions.clear(); }
CsgVersionStamp& CsgRaySurfaceEvents::getVersions() { return versions; }
const CsgVersionStamp& CsgRaySurfaceEvents::getVersions() const { return versions; }
CsgRayLeafBatch& CsgRaySurfaceEvents::getLeaves() { return leaves; }
const CsgRayLeafBatch& CsgRaySurfaceEvents::getLeaves() const { return leaves; }
long int CsgRaySurfaceEvents::size() const { return events.size(); }
const CsgRayEventReference* CsgRaySurfaceEvents::get(long int index) const
{ return index>=0 && index<events.size() ? &events.get(index) : (const CsgRayEventReference*)NULL; }
double CsgRaySurfaceEvents::getT(long int index) const
{
    /// BORROW: result of `CsgRaySurfaceEvents::get`; valid in this function; never deleted here.
    const CsgRayEventReference* referenceRef=get(index);
    if (!referenceRef) return Double::NaN;
    /// BORROW: result of `CsgRayLeafBatch::get`; valid in this function; never deleted here.
    const CsgRayLeaf* leafRef=leaves.get(referenceRef->getLeafIndex());
    if (!leafRef || referenceRef->getBoundaryIndex()<0 ||
        referenceRef->getBoundaryIndex()>=leafRef->getClassification().getBoundaries().size()) return Double::NaN;
    return leafRef->getClassification().getBoundaries().get(referenceRef->getBoundaryIndex()).getT();
}
BOOLEAN CsgRaySurfaceEvents::add(const CsgRayEventReference& reference)
{
    /// BORROW: result of `CsgRayLeafBatch::get`; valid in this function; never deleted here.
    const CsgRayLeaf* leafRef=leaves.get(reference.getLeafIndex());
    if (!leafRef || reference.getBoundaryIndex()<0 ||
        reference.getBoundaryIndex()>=leafRef->getClassification().getBoundaries().size()) return FALSE;
    const double t=leafRef->getClassification().getBoundaries().get(reference.getBoundaryIndex()).getT();
    long int position=events.size();
    while (position>0) {
        const CsgRayEventReference& before=events.get(position-1);
        const double beforeT=getT(position-1);
        if (beforeT<t || (beforeT==t && (before.getLeafIndex()<reference.getLeafIndex() ||
            (before.getLeafIndex()==reference.getLeafIndex() && before.getBoundaryIndex()<reference.getBoundaryIndex())))) break;
        --position;
    }
    if (!events.add(reference)) return FALSE;
    for (long int i=events.size()-1;i>position;--i) events.set(i,events.get(i-1));
    events.set(position,reference);
    return TRUE;
}
