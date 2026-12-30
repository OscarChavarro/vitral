#ifndef __RENDER_PRIMITIVE__
#define __RENDER_PRIMITIVE__

#include <stddef.h>

#include "vsdk/toolkit/common/memoryManagement/SharedPointer.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

#include "vsdk/toolkit/environment/geometry/Geometry.h"

/**
One geometry to draw, with its transformation and material. Lists of
primitives are the technology independent way for the application to
describe feedback geometry (debug entities, editor overlays): each rendering
technology draws them with its own renderer, so they are portable to new
technologies by writing only that renderer.

C++ port note: a primitive is a value; its geometry, which can be shared by
several primitives (as garbage collected references in Java), is held by a
`SharedPointer`, which deletes it with the last primitive that uses it.
*/
class RenderPrimitive {
private:
    SharedPointer<Geometry> geometry;
    Matrix4x4d transform;
    SimpleMaterial material;

public:
    // Only used by ArrayList
    RenderPrimitive() {}

    /**
    @param geometry geometry to draw, shared by its primitives
    @param transform transformation from geometry to world coordinates
    @param material material of the geometry
    */
    RenderPrimitive(const SharedPointer<Geometry>& geometry,
                    const Matrix4x4d& transform,
                    const SimpleMaterial& material)
        : geometry(geometry), transform(transform), material(material) {}

    Geometry* getGeometry() const
    {
        return geometry.get();
    }

    const Matrix4x4d& getTransform() const
    {
        return transform;
    }

    const SimpleMaterial& getMaterial() const
    {
        return material;
    }
};

#endif
