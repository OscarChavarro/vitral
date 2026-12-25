#ifndef __INSTANCE_RAY_CROSSING_BUFFER__
#define __INSTANCE_RAY_CROSSING_BUFFER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
class SceneSolid;
class Material;

// Buffers events so a failed source query never emits a partial result.
class InstanceRayCrossingBuffer : public RayCrossingSink {
private:
    java::ArrayList<RayBoundary> boundaries;
    java::ArrayList<RayCrossingKind> kinds;
    /// BORROW: bodies of the events received or the body of this buffer, owned by the scene; valid
    /// during the ray query.
    java::ArrayList<const SceneSolid*> bodies;
    /// BORROW: materials of the events received or the one of this buffer, owned by their bodies;
    /// valid during the ray query.
    java::ArrayList<Material*> materials;
    RayInstanceStep instance;
    /// BORROW: body that emits the crossings; valid during the ray query; never deleted here.
    const SceneSolid* bodyRef;
    /// BORROW: material of the body that emits the crossings, may be null; valid during the ray
    /// query.
    Material* materialRef;
    bool failed;
public:
    /// BORROW: `bodyRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    /// BORROW: `materialRef`: kept in attribute `materialRef` (see its owner); never deleted here.
    InstanceRayCrossingBuffer(const RayInstanceStep& instance, const SceneSolid* bodyRef, Material* materialRef);
    void crossing(const RayCrossing& event) override;
    bool isValid() const;
    void deliver(RayCrossingSink& sink) const;
};
#endif
