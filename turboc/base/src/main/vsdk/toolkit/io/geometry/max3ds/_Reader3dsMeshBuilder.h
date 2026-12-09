#ifndef ___READER_3DS_MESH_BUILDER__
#define ___READER_3DS_MESH_BUILDER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

class PersistenceElement;
class TriangleMesh;
class _Reader3dsChunk;
class _Reader3dsMaterialLibrary;

/**
Builds the triangle mesh of a `_Reader3dsChunk::ID_TRIANGLE_MESH` chunk: its
vertices, texture coordinates, triangles and the materials of its triangles.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMeshBuilder`. C++
port notes: `read` answers a `PersistenceStatus`, or
`_Reader3dsChunk::FORMAT_ERROR` with its problem when a material mapping
names a triangle the mesh does not have (Java throws an `IOException`). The
mesh owns its materials (`TriangleMesh::setOwnsMaterials`); its textures
belong to the scene.
*/
class _Reader3dsMeshBuilder {
public:
    /**
    Reads the mesh of the chunk into `outMesh`.
    @param outProblem why the mesh is not consistent, for `FORMAT_ERROR`
    */
    static int read(const _Reader3dsChunk &meshChunk, _Reader3dsMaterialLibrary *materials,
                    TriangleMesh *outMesh, String *outProblem);

private:
    ArrayList<double> positions;
    ArrayList<double> uvs;
    ArrayList<long> triangles;
    ArrayList<_Reader3dsMaterialMapping> mappings;

    _Reader3dsMeshBuilder();

    int readSubChunk(const _Reader3dsChunk &chunk);
    static int readVertices(const _Reader3dsChunk &chunk, ArrayList<double> *outPositions);
    static int readTexCoords(const _Reader3dsChunk &chunk, ArrayList<double> *outUvs);
    static int readFloats(PersistenceElement *data, int count, ArrayList<double> *values);
    int readTriangleList(const _Reader3dsChunk &chunk);
    int readFaces(const _Reader3dsChunk &chunk);
    int build(_Reader3dsMaterialLibrary *materials, TriangleMesh *mesh, String *outProblem);
    long mappedTriangles() const;
    static void setTriangles(TriangleMesh *mesh, const ArrayList<long> &indexes);
    int setTrianglesByMaterial(TriangleMesh *mesh, _Reader3dsMaterialLibrary *materials,
                               String *outProblem);
};

#endif
