#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"

OpenGL4MeshBuilder::OpenGL4MeshBuilder(double characteristicSize)
    : TriangleArrayBuilder(characteristicSize, true)
{
}

OpenGL4MeshRenderer::Mesh* OpenGL4MeshBuilder::build()
{
    TriangleArrays a = buildArrays();
    return toMesh(&a);
}

OpenGL4MeshRenderer::Mesh* OpenGL4MeshBuilder::toMesh(const TriangleArrays* a)
{
    if ( a == nullptr ) {
        return nullptr;
    }
    OpenGL4MeshRenderer::Mesh* mesh =
        new OpenGL4MeshRenderer::Mesh(a->getCharacteristicSize());

    mesh->positions = a->getPositions();
    mesh->normals = a->getNormals();
    mesh->uvs = a->getUvs();
    mesh->tangents = a->getTangents();
    mesh->biNormals = a->getBiNormals();
    mesh->vertexCount = a->getVertexCount();
    mesh->setFrontVertexCount(a->getFrontVertexCount());
    return mesh;
}
