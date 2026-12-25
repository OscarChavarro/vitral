#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.h"

InstanceRayCrossingBuffer::InstanceRayCrossingBuffer(const RayInstanceStep& value,
    const SceneSolid* ownerRef, Material* appearanceRef) : instance(value), bodyRef(ownerRef),
    materialRef(appearanceRef), failed(FALSE) {}
void InstanceRayCrossingBuffer::crossing(const RayCrossing& event)
{
    if (failed) return;
    RayBoundary boundary(event);
    if (!boundary.appendInstance(instance) || !boundaries.add(boundary) || !kinds.add(event.getKind()) ||
        !bodies.add(event.getBody() ? event.getBody() : bodyRef) || !materials.add(event.getMaterial() ? event.getMaterial() : materialRef))
        failed = TRUE;
}
BOOLEAN InstanceRayCrossingBuffer::isValid() const { return !failed; }
void InstanceRayCrossingBuffer::deliver(RayCrossingSink& sink) const
{
    if (failed) return;
    for (long int i=0; i<boundaries.size(); ++i) {
        RayCrossing event(boundaries.get(i).getT(), boundaries.get(i).getGeometry(), kinds.get(i));
        ((RayBoundary&)(event)) = boundaries.get(i);
        event.setBody(bodies.get(i)); event.setMaterial(materials.get(i));
        sink.crossing(event);
    }
}
