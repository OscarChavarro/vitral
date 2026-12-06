#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.h"

OpenGL1MeshBuilder::OpenGL1MeshBuilder(double characteristicSize)
    : TriangleArrayBuilder(characteristicSize, FALSE)
{
}

OpenGL1MeshRenderer::Mesh* OpenGL1MeshBuilder::build()
{
    TriangleArrays a = buildArrays();
    return toMesh(&a);
}

OpenGL1MeshRenderer::Mesh* OpenGL1MeshBuilder::toMesh(const TriangleArrays* a)
{
    if ( a == NULL ) {
        return NULL;
    }
    OpenGL1MeshRenderer::Mesh* mesh =
        new OpenGL1MeshRenderer::Mesh(a->getCharacteristicSize());

    mesh->positions = a->getPositions();
    mesh->normals = a->getNormals();
    mesh->uvs = a->getUvs();
    mesh->vertexCount = a->getVertexCount();
    mesh->setFrontVertexCount(a->getFrontVertexCount());
    return mesh;
}
