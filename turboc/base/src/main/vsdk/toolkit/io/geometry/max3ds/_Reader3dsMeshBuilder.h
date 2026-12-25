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
    Reads the mesh of the chunk into `outMeshRef`.
    @param outProblemRef why the mesh is not consistent, for `FORMAT_ERROR`
    */
    /// BORROW: `materialsRef`, `outMeshRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static int read(const _Reader3dsChunk &meshChunk, _Reader3dsMaterialLibrary *materialsRef,
                    TriangleMesh *outMeshRef, String *outProblemRef);

private:
    ArrayList<double> positions;
    ArrayList<double> uvs;
    ArrayList<long> triangles;
    ArrayList<_Reader3dsMaterialMapping> mappings;

    _Reader3dsMeshBuilder();

    int readSubChunk(const _Reader3dsChunk &chunk);
    /// BORROW: `outPositionsRef`: valid during the call; never deleted here.
    static int readVertices(const _Reader3dsChunk &chunk, ArrayList<double> *outPositionsRef);
    /// BORROW: `outUvsRef`: valid during the call; never deleted here.
    static int readTexCoords(const _Reader3dsChunk &chunk, ArrayList<double> *outUvsRef);
    /// BORROW: `dataRef`, `valuesRef`: valid during the call; never deleted here.
    static int readFloats(PersistenceElement *dataRef, int count, ArrayList<double> *valuesRef);
    int readTriangleList(const _Reader3dsChunk &chunk);
    int readFaces(const _Reader3dsChunk &chunk);
    /// BORROW: `materialsRef`, `meshRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    int build(_Reader3dsMaterialLibrary *materialsRef, TriangleMesh *meshRef, String *outProblemRef);
    long mappedTriangles() const;
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    static void setTriangles(TriangleMesh *meshRef, const ArrayList<long> &indexes);
    /// BORROW: `meshRef`, `materialsRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    int setTrianglesByMaterial(TriangleMesh *meshRef, _Reader3dsMaterialLibrary *materialsRef,
                               String *outProblemRef);
};

#endif
