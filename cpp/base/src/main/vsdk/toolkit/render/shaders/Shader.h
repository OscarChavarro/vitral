#ifndef __SHADER__
#define __SHADER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class RayHit;
class Light;
class SceneIntersector;
class SurfaceAppearance;
class TraceWorkspace;

class Shader {
public:
    struct LocalShadingResult {
    private:
        Vector3Dd normal;
        ColorRgb color;

    public:
        LocalShadingResult(const Vector3Dd& n, const ColorRgb& c) : normal(n), color(c) {}

        const Vector3Dd &getNormal() const { return normal; }
        const ColorRgb &getColor() const { return color; }
    };

    virtual ~Shader() {}

    /**
    Light that leaves a surface point towards the viewer, without the
    reflected and transmitted rays.
    @param infoRef the point: position, normal, tangent and texture coordinates
    @param scene finds the bodies that cast shadows
    @param surface material and maps of the point; the material is not null
    */
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    virtual LocalShadingResult shadeLocal(
        RayHit* infoRef,
        double viewX,
        double viewY,
        double viewZ,
        java::ArrayList<Light*>& lights,
        const SceneIntersector& scene,
        const SurfaceAppearance& surface,
        TraceWorkspace* workspaceRef) = 0;
};

#endif
