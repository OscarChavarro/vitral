#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.h"
#include "vsdk/toolkit/media/image/Image.h"

// The label types, as Java names its classes
/// BORROW: string constant; never deleted.
static const char* const TRIANGLE_MESH_TYPE =
    "vsdk.toolkit.environment.geometry.surface.TriangleMesh";
/// BORROW: string constant; never deleted.
static const char* const VECTOR3_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd";
/// BORROW: string constant; never deleted.
static const char* const VECTOR3_ARRAY_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]";
/// BORROW: string constant; never deleted.
static const char* const VECTOR2_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd";
/// BORROW: string constant; never deleted.
static const char* const VECTOR2_ARRAY_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]";
/// BORROW: string constant; never deleted.
static const char* const INT_ARRAY_TYPE = "int[]";
/// BORROW: string constant; never deleted.
static const char* const INT_MATRIX_TYPE = "int[][]";

_Reader3dsMeshBuilder::_Reader3dsMeshBuilder() :
    positions(), uvs(), triangles(), mappings()
{
}

int _Reader3dsMeshBuilder::read(const _Reader3dsChunk& meshChunk,
                                _Reader3dsMaterialLibrary* materialsRef,
                                TriangleMesh* outMeshRef, java::String* outProblemRef)
{
    _Reader3dsMeshBuilder builder;
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = meshChunk.getData();
    bool more = false;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(TRIANGLE_MESH_TYPE,
        "triangleMesh");
    int status = meshChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk chunk;
        status = meshChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK ) {
            switch ( chunk.getId() ) {
              case _Reader3dsChunk::ID_VERTEX_LIST:
                status = readVertices(chunk, &builder.positions);
                break;
              case _Reader3dsChunk::ID_MAP_LIST:
                status = readTexCoords(chunk, &builder.uvs);
                break;
              case _Reader3dsChunk::ID_TRIANGLE_LIST:
                status = builder.readTriangleList(chunk);
                break;
              default:
                break;
            }
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        dataRef->endLabel(lRef);
        if ( status == PERSISTENCE_OK ) {
            status = meshChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    return builder.build(materialsRef, outMeshRef, outProblemRef);
}

/// A count, and that many vertices of three coordinates
int _Reader3dsMeshBuilder::readVertices(const _Reader3dsChunk& chunk,
                                        java::ArrayList<double>* outPositionsRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = chunk.getData();
    int count = 0;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    int status = dataRef->readUInt16LE(&count);
    outPositionsRef->clear();
    if ( status == PERSISTENCE_OK ) {
        outPositionsRef->ensureCapacity(3L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(VECTOR3_TYPE, "vertex");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            float value = 0;
            status = dataRef->readFloat32LE(&value);
            outPositionsRef->add(value);
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return status;
}

/// A count, and that many texture coordinates (u, v)
int _Reader3dsMeshBuilder::readTexCoords(const _Reader3dsChunk& chunk,
                                         java::ArrayList<double>* outUvsRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = chunk.getData();
    int count = 0;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(VECTOR2_ARRAY_TYPE,
        "texCoords");
    int status = dataRef->readUInt16LE(&count);
    outUvsRef->clear();
    if ( status == PERSISTENCE_OK ) {
        outUvsRef->ensureCapacity(2L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(VECTOR2_TYPE, "texCoord");
        for ( int k = 0; k < 2 && status == PERSISTENCE_OK; k++ ) {
            float value = 0;
            status = dataRef->readFloat32LE(&value);
            outUvsRef->add(value);
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return status;
}

/**
A count, that many faces (three vertex indices and a word of flags, which is
ignored) and the sub-chunks that give the material of the faces.
*/
int _Reader3dsMeshBuilder::readTriangleList(const _Reader3dsChunk& chunk)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = chunk.getData();
    bool more = false;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(INT_MATRIX_TYPE, "faces");
    int status = readFaces(chunk);
    if ( status == PERSISTENCE_OK ) {
        status = chunk.hasSubChunk(&more);
    }
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk subChunk;
        status = chunk.nextSubChunk(&subChunk);
        if ( status == PERSISTENCE_OK &&
             subChunk.getId() == _Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE ) {
            _Reader3dsMaterialMapping mapping;
            status = _Reader3dsMaterialMapping::read(subChunk, &mapping);
            if ( status == PERSISTENCE_OK ) {
                mappings.add(mapping);
            }
        }
        if ( status == PERSISTENCE_OK ) {
            status = subChunk.skipRest();
        }
        dataRef->endLabel(lRef);
        if ( status == PERSISTENCE_OK ) {
            status = chunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}

int _Reader3dsMeshBuilder::readFaces(const _Reader3dsChunk& chunk)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = chunk.getData();
    int count = 0;

    int status = dataRef->readUInt16LE(&count);
    triangles.clear();
    if ( status == PERSISTENCE_OK ) {
        triangles.ensureCapacity(3L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(INT_ARRAY_TYPE, "face");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            int index = 0;
            status = dataRef->readUInt16LE(&index);
            triangles.add(index);
        }
        int flags = 0;
        if ( status == PERSISTENCE_OK ) {
            status = dataRef->readUInt16LE(&flags);
        }
        dataRef->endLabel(lRef);
    }
    return status;
}

int _Reader3dsMeshBuilder::build(_Reader3dsMaterialLibrary* materialsRef,
                                 TriangleMesh* meshRef, java::String* outProblemRef)
{
    int numVertices = (int)(positions.size() / 3);

    meshRef->initVertexPositionsArray(numVertices);
    meshRef->initVertexNormalsArray();
    meshRef->initVertexUvsArray();
    java::ArrayList<double>& meshPositions = meshRef->getVertexPositions();
    for ( long i = 0; i < 3L * numVertices; i++ ) {
        meshPositions.set(i, positions.get(i));
    }
    java::ArrayList<double>& meshUvs = meshRef->getVertexUvs();
    for ( long i = 0; i < uvs.size() && i < 2L * numVertices; i++ ) {
        meshUvs.set(i, uvs.get(i));
    }
    if ( mappedTriangles() == 0 ) {
        setTriangles(meshRef, triangles);
    }
    else {
        int status = setTrianglesByMaterial(meshRef, materialsRef, outProblemRef);
        if ( status != PERSISTENCE_OK ) {
            return status;
        }
    }
    meshRef->calculateNormals();
    return PERSISTENCE_OK;
}

int _Reader3dsMeshBuilder::mappedTriangles() const
{
    int count = 0;
    for ( long i = 0; i < mappings.size(); i++ ) {
        count += (int)mappings.get(i).getTriangles().size();
    }
    return count;
}

void _Reader3dsMeshBuilder::setTriangles(TriangleMesh* meshRef,
                                         const java::ArrayList<int>& indexes)
{
    meshRef->initTriangleArrays((int)(indexes.size() / 3));
    java::ArrayList<int>& meshIndexes = meshRef->getTriangleIndexes();
    for ( long i = 0; i < indexes.size(); i++ ) {
        meshIndexes.set(i, indexes.get(i));
    }
}

/**
Orders the triangles by material, as the mappings list them, with a material
and texture range for each mapping. Triangles that no mapping lists are left
out.
*/
int _Reader3dsMeshBuilder::setTrianglesByMaterial(
    TriangleMesh* meshRef, _Reader3dsMaterialLibrary* materialsRef,
    java::String* outProblemRef)
{
    long numMappings = mappings.size();
    long numTriangles = triangles.size() / 3;
    java::ArrayList<int> ordered;
    java::ArrayList<SimpleMaterial*> meshMaterials;
    java::ArrayList<Image*> textures;
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList< java::ArrayList<int> > textureRanges;
    int end = 0;

    ordered.ensureCapacity(3L * mappedTriangles());
    for ( long i = 0; i < numMappings; i++ ) {
        const _Reader3dsMaterialMapping& mapping = mappings.get(i);
        meshMaterials.add(materialsRef->material(mapping.getMaterialName()));
        /// BORROW: result of `_Reader3dsMaterialLibrary::texture`; valid in this function; never
        /// deleted here.
        Image* textureRef = materialsRef->texture(mapping.getMaterialName());
        textures.add(textureRef);
        for ( long j = 0; j < mapping.getTriangles().size(); j++ ) {
            int triangle = mapping.getTriangles().get(j);
            if ( triangle >= numTriangles ) {
                for ( long k = 0; k < meshMaterials.size(); k++ ) {
                    delete meshMaterials.get(k);
                }
                *outProblemRef = java::String("3DS material \"") +
                    mapping.getMaterialName() + "\" uses triangle " +
                    java::String::valueOf(triangle) + " of a mesh with " +
                    java::String::valueOf(numTriangles);
                return _Reader3dsChunk::FORMAT_ERROR;
            }
            for ( int k = 0; k < 3; k++ ) {
                ordered.add(triangles.get(3L * triangle + k));
            }
            end++;
        }
        java::ArrayList<int> materialRange;
        materialRange.add(end);
        materialRange.add((int)i);
        materialRanges.add(materialRange);
        java::ArrayList<int> textureRange;
        textureRange.add(end);
        textureRange.add(textureRef == nullptr ? 0 : (int)i + 1);
        textureRanges.add(textureRange);
    }
    setTriangles(meshRef, ordered);
    meshRef->setMaterials(meshMaterials);
    meshRef->setOwnsMaterials(true);
    meshRef->setTextures(textures);
    meshRef->setMaterialRanges(materialRanges);
    meshRef->setTextureRanges(textureRanges);
    return PERSISTENCE_OK;
}
