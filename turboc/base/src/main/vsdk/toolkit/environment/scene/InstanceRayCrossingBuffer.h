#ifndef __INSTNC_RY_CRSSNG_BFFR__
#define __INSTNC_RY_CRSSNG_BFFR__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
class SceneSolid;
class Material;

// Buffers events so a failed source query never emits a partial result.
class InstanceRayCrossingBuffer : public RayCrossingSink {
private:
    ArrayList<RayBoundary> boundaries;
    ArrayList<RayCrossingKind::Value> kinds;
    /// BORROW: bodies of the events received or the body of this buffer, owned by the scene; valid
    /// during the ray query.
    ArrayList<const SceneSolid*> bodies;
    /// BORROW: materials of the events received or the one of this buffer, owned by their bodies;
    /// valid during the ray query.
    ArrayList<Material*> materials;
    RayInstanceStep instance;
    /// BORROW: body that emits the crossings; valid during the ray query; never deleted here.
    const SceneSolid* bodyRef;
    /// BORROW: material of the body that emits the crossings, may be null; valid during the ray
    /// query.
    Material* materialRef;
    BOOLEAN failed;
public:
    /// BORROW: `bodyRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    /// BORROW: `materialRef`: kept in attribute `materialRef` (see its owner); never deleted here.
    InstanceRayCrossingBuffer(const RayInstanceStep& instance, const SceneSolid* bodyRef, Material* materialRef);
    virtual void crossing(const RayCrossing& event);
    BOOLEAN isValid() const;
    void deliver(RayCrossingSink& sink) const;
};
#endif
