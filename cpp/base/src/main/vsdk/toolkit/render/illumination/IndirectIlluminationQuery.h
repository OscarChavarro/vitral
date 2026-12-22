#ifndef __INDIRECT_ILLUMINATION_QUERY__
#define __INDIRECT_ILLUMINATION_QUERY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Light;
class RayHit;
class SimpleMaterial;

/**
What an `IndirectIlluminationProvider` reads about the surface point being
shaded: the lights of the scene, the hit (point, texture coordinate, mesh
and triangle identifiers), the shading normal (after the bump map) and the
material. The caller owns all of them; the query only points to them.

Immutable value.
*/
class IndirectIlluminationQuery {
  private:
    const java::ArrayList<Light*>* lights;
    const RayHit* hit;
    Vector3Dd shadingNormal;
    const SimpleMaterial* material;

  public:
    IndirectIlluminationQuery(
        const java::ArrayList<Light*>& inLights,
        const RayHit* inHit,
        const Vector3Dd& inShadingNormal,
        const SimpleMaterial* inMaterial) :
        lights(&inLights),
        hit(inHit),
        shadingNormal(inShadingNormal),
        material(inMaterial)
    {
    }

    const java::ArrayList<Light*>& getLights() const { return *lights; }
    const RayHit* getHit() const { return hit; }
    const Vector3Dd& getShadingNormal() const { return shadingNormal; }
    const SimpleMaterial* getMaterial() const { return material; }
};

#endif
