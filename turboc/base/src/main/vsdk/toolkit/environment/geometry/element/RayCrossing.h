#ifndef __RAY_CROSSING__
#define __RAY_CROSSING__

#include "vsdk/toolkit/environment/geometry/element/RayCrossingKind.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"

class Geometry;
class SceneSolid;
class Material;

// Leaf identity and optional instance/material attribution; pointers are borrowed.
class RayCrossing : public RayBoundary {
public:
    typedef RayCrossingKind::Value Kind;
private:
    Kind kind;
    const SceneSolid* body;
    Material* material;

public:
    RayCrossing(double t, const Geometry* geometry, Kind kind);

    Kind getKind() const { return kind; }
    void setKind(Kind value) { kind = value; }
    const SceneSolid *getBody() const { return body; }
    void setBody(const SceneSolid *value) { body = value; }
    Material *getMaterial() const { return material; }
    void setMaterial(Material *value) { material = value; }
};

#endif
