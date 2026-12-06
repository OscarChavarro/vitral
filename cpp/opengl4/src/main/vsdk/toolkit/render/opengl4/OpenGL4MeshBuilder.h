#ifndef __OPEN_GL_4_MESH_BUILDER__
#define __OPEN_GL_4_MESH_BUILDER__

#include "vsdk/toolkit/render/TriangleArrayBuilder.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

/**
Builds an `OpenGL4MeshRenderer::Mesh` from the triangles of a
tessellated surface, with tangents and binormals for bump mapping: the
triangles and their arrays come from `TriangleArrayBuilder`, of `base`.

C++ counterpart of Java's `Jogl4MeshBuilder`.
*/
class OpenGL4MeshBuilder : public TriangleArrayBuilder {
public:
    explicit OpenGL4MeshBuilder(double characteristicSize);

    /**
    @return a new mesh with the triangles added, owned by the caller
    */
    OpenGL4MeshRenderer::Mesh* build();

    /**
    @param a triangle arrays with tangent frames (i.e. from
    `GeometryTessellator::tessellate(geometry, true)`), or null
    @return a new mesh (owned by the caller) with the arrays, or null if there
    are none
    */
    static OpenGL4MeshRenderer::Mesh* toMesh(const TriangleArrays* a);
};

#endif
