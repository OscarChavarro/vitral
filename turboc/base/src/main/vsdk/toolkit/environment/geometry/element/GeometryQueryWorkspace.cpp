#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
GeometryQueryWorkspace::GeometryQueryWorkspace() : solid(), bounds(), hit(), scratch(), scratchDepth(0) {}
GeometryQueryWorkspace::~GeometryQueryWorkspace()
{
    for (long i = 0; i < scratch.size(); i++) delete scratch.get(i);
}
RaySolidClassification& GeometryQueryWorkspace::solidResult() { return solid; }
GeometryBounds& GeometryQueryWorkspace::boundsResult() { return bounds; }
RayHit& GeometryQueryWorkspace::hitResult() { return hit; }
RaySolidClassification* GeometryQueryWorkspace::acquireSolidScratch()
{
    if (scratchDepth == scratch.size()) {
        /// OWN: handed to list `scratch`, deleted in this function.
        RaySolidClassification* value = new RaySolidClassification();
        try {
            if (!scratch.add(value)) { delete value; return NULL; }
        }
        
#ifndef VSDK_WITHOUT_EXCEPTIONS
catch (...) {
            delete value;
            throw;
        }
#endif

    }
    /// BORROW: element of `scratch`; valid in this function; never deleted here.
    RaySolidClassification* resultRef = scratch.get(scratchDepth++);
    resultRef->clear();
    return resultRef;
}
BOOLEAN GeometryQueryWorkspace::releaseSolidScratch(RaySolidClassification* valueRef)
{
    if (scratchDepth == 0 || valueRef != scratch.get(scratchDepth - 1)) return FALSE;
    valueRef->clear();
    scratchDepth--;
    return TRUE;
}
void GeometryQueryWorkspace::clear()
{
    solid.clear(); bounds.setUnsupported(); hit.clear();
    for (long i = 0; i < scratchDepth; i++) scratch.get(i)->clear();
    scratchDepth = 0;
}
