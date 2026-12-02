#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.h"

InstanceRayCrossingBuffer::InstanceRayCrossingBuffer(const RayInstanceStep& value,
    const SceneSolid* owner, Material* appearance) : instance(value), body(owner),
    material(appearance), failed(FALSE) {}
void InstanceRayCrossingBuffer::crossing(const RayCrossing& event)
{
    if (failed) return;
    RayBoundary boundary(event);
    if (!boundary.appendInstance(instance) || !boundaries.add(boundary) || !kinds.add(event.kind) ||
        !bodies.add(event.body ? event.body : body) || !materials.add(event.material ? event.material : material))
        failed = TRUE;
}
BOOLEAN InstanceRayCrossingBuffer::isValid() const { return !failed; }
void InstanceRayCrossingBuffer::deliver(RayCrossingSink& sink) const
{
    if (failed) return;
    for (long int i=0; i<boundaries.size(); ++i) {
        RayCrossing event(boundaries.get(i).t, boundaries.get(i).geometry, kinds.get(i));
        ((RayBoundary&)(event)) = boundaries.get(i);
        event.body = bodies.get(i); event.material = materials.get(i);
        sink.crossing(event);
    }
}
