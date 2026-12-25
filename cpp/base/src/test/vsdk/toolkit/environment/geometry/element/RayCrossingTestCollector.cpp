#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "java/util/ArrayList.txx"

RayCrossingTestCollector::RayCrossingTestCollector() {}
RayCrossingTestCollector::~RayCrossingTestCollector() {}

void RayCrossingTestCollector::crossing(const RayCrossing& event)
{
    roots.add(event.getT());
    kinds.add(event.getKind());
    geometries.add(event.getGeometry());
    surfaceIndices.add((int)event.getSurfaceIndex());
    instanceCounts.add((int)event.getInstanceCount());
}
