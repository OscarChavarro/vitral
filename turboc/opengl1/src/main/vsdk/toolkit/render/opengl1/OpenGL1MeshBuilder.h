#ifndef __OPEN_GL_1_MESH_BUILDER__
#define __OPEN_GL_1_MESH_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"

/**
Builds an `OpenGL1MeshRenderer::Mesh` from the triangles of a tessellated
surface: the triangles and their arrays come from `TriangleArrayBuilder`, of
`base`. No tangents nor binormals are built, as there is no bump mapping in
the fixed function pipeline.

C++ counterpart of Java's `Jogl2MeshBuilder`.
*/
class OpenGL1MeshBuilder : public TriangleArrayBuilder {
public:
    explicit OpenGL1MeshBuilder(double characteristicSize);

    /**
    @return a new mesh with the triangles added, owned by the caller
    */
    OpenGL1MeshRenderer::Mesh* build();

    /**
    @param a triangle arrays (i.e. from
    `GeometryTessellator::tessellate(geometry, FALSE)`), or null
    @return a new mesh (owned by the caller) with the arrays, or null if there
    are none
    */
    static OpenGL1MeshRenderer::Mesh* toMesh(const TriangleArrays* a);
};

#endif
