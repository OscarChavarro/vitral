#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.h"
#include "vsdk/toolkit/media/image/Image.h"

// The label types, as Java names its classes
/// BORROW: string constant; never deleted.
static const char *TRIANGLE_MESH_TYPE = "vsdk.toolkit.environment.geometry.surface.TriangleMesh";
/// BORROW: string constant; never deleted.
static const char *VECTOR3_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd";
/// BORROW: string constant; never deleted.
static const char *VECTOR3_ARRAY_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]";
/// BORROW: string constant; never deleted.
static const char *VECTOR2_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd";
/// BORROW: string constant; never deleted.
static const char *VECTOR2_ARRAY_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]";
/// BORROW: string constant; never deleted.
static const char *INT_ARRAY_TYPE = "int[]";
/// BORROW: string constant; never deleted.
static const char *INT_MATRIX_TYPE = "int[][]";

_Reader3dsMeshBuilder::_Reader3dsMeshBuilder(): positions(), uvs(), triangles(), mappings()
{
}

int
_Reader3dsMeshBuilder::read(const _Reader3dsChunk &meshChunk, _Reader3dsMaterialLibrary *materialsRef,
                            TriangleMesh *outMeshRef, String *outProblemRef)
{
    _Reader3dsMeshBuilder builder;
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = meshChunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(TRIANGLE_MESH_TYPE, "triangleMesh");
    result = meshChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = meshChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK ) {
            result = builder.readSubChunk(chunk);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = meshChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    return builder.build(materialsRef, outMeshRef, outProblemRef);
}

int
_Reader3dsMeshBuilder::readSubChunk(const _Reader3dsChunk &chunk)
{
    if ( chunk.getId() == _Reader3dsChunk::ID_VERTEX_LIST ) {
        return readVertices(chunk, &positions);
    }
    if ( chunk.getId() == _Reader3dsChunk::ID_MAP_LIST ) {
        return readTexCoords(chunk, &uvs);
    }
    if ( chunk.getId() == _Reader3dsChunk::ID_TRIANGLE_LIST ) {
        return readTriangleList(chunk);
    }
    return PERSISTENCE_OK;
}

int
_Reader3dsMeshBuilder::readFloats(PersistenceElement *dataRef, int count, ArrayList<double> *valuesRef)
{
    float value;
    int result = PERSISTENCE_OK;
    int k;

    for ( k = 0; k < count && result == PERSISTENCE_OK; k++ ) {
        value = 0;
        result = dataRef->readFloat32LE(&value);
        valuesRef->add(value);
    }
    return result;
}

/// A count, and that many vertices of three coordinates
int
_Reader3dsMeshBuilder::readVertices(const _Reader3dsChunk &chunk, ArrayList<double> *outPositionsRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = chunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *vertexLabelRef;
    long count = 0;
    long i;
    int result;

    labelRef = dataRef->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    result = dataRef->readUInt16LE(&count);
    outPositionsRef->clear();
    if ( result == PERSISTENCE_OK ) {
        outPositionsRef->ensureCapacity(3 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        vertexLabelRef = dataRef->startLabel(VECTOR3_TYPE, "vertex");
        result = readFloats(dataRef, 3, outPositionsRef);
        dataRef->endLabel(vertexLabelRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

/// A count, and that many texture coordinates (u, v)
int
_Reader3dsMeshBuilder::readTexCoords(const _Reader3dsChunk &chunk, ArrayList<double> *outUvsRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = chunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *texCoordLabelRef;
    long count = 0;
    long i;
    int result;

    labelRef = dataRef->startLabel(VECTOR2_ARRAY_TYPE, "texCoords");
    result = dataRef->readUInt16LE(&count);
    outUvsRef->clear();
    if ( result == PERSISTENCE_OK ) {
        outUvsRef->ensureCapacity(2 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        texCoordLabelRef = dataRef->startLabel(VECTOR2_TYPE, "texCoord");
        result = readFloats(dataRef, 2, outUvsRef);
        dataRef->endLabel(texCoordLabelRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

/**
A count, that many faces (three vertex indices and a word of flags, which is
ignored) and the sub-chunks that give the material of the faces.
*/
int
_Reader3dsMeshBuilder::readTriangleList(const _Reader3dsChunk &chunk)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = chunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk subChunk;
    _Reader3dsMaterialMapping mapping;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(INT_MATRIX_TYPE, "faces");
    result = readFaces(chunk);
    if ( result == PERSISTENCE_OK ) {
        result = chunk.hasSubChunk(&more);
    }
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = chunk.nextSubChunk(&subChunk);
        if ( result == PERSISTENCE_OK && subChunk.getId() == _Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE ) {
            result = _Reader3dsMaterialMapping::read(subChunk, &mapping);
            if ( result == PERSISTENCE_OK ) {
                mappings.add(mapping);
            }
        }
        if ( result == PERSISTENCE_OK ) {
            result = subChunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = chunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
_Reader3dsMeshBuilder::readFaces(const _Reader3dsChunk &chunk)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = chunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *faceLabelRef;
    long count = 0;
    long index;
    long flags;
    long i;
    int k;
    int result;

    result = dataRef->readUInt16LE(&count);
    triangles.clear();
    if ( result == PERSISTENCE_OK ) {
        triangles.ensureCapacity(3 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        faceLabelRef = dataRef->startLabel(INT_ARRAY_TYPE, "face");
        for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
            index = 0;
            result = dataRef->readUInt16LE(&index);
            triangles.add(index);
        }
        flags = 0;
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readUInt16LE(&flags);
        }
        dataRef->endLabel(faceLabelRef);
    }
    return result;
}

int
_Reader3dsMeshBuilder::build(_Reader3dsMaterialLibrary *materialsRef, TriangleMesh *meshRef,
                             String *outProblemRef)
{
    int numVertices = (int)(positions.size() / 3);
    long i;
    int result;

    meshRef->initVertexPositionsArray(numVertices);
    meshRef->initVertexNormalsArray();
    meshRef->initVertexUvsArray();
    ArrayList<double> &meshPositions = meshRef->getVertexPositions();
    for ( i = 0; i < 3L * numVertices; i++ ) {
        meshPositions.set(i, positions.get(i));
    }
    ArrayList<double> &meshUvs = meshRef->getVertexUvs();
    for ( i = 0; i < uvs.size() && i < 2L * numVertices; i++ ) {
        meshUvs.set(i, uvs.get(i));
    }
    if ( mappedTriangles() == 0 ) {
        setTriangles(meshRef, triangles);
    }
    else {
        result = setTrianglesByMaterial(meshRef, materialsRef, outProblemRef);
        if ( result != PERSISTENCE_OK ) {
            return result;
        }
    }
    meshRef->calculateNormals();
    return PERSISTENCE_OK;
}

long
_Reader3dsMeshBuilder::mappedTriangles() const
{
    long count = 0;
    long i;

    for ( i = 0; i < mappings.size(); i++ ) {
        count += mappings.get(i).getTriangles().size();
    }
    return count;
}

void
_Reader3dsMeshBuilder::setTriangles(TriangleMesh *meshRef, const ArrayList<long> &indexes)
{
    long i;

    meshRef->initTriangleArrays((int)(indexes.size() / 3));
    ArrayList<int> &meshIndexes = meshRef->getTriangleIndexes();
    for ( i = 0; i < indexes.size(); i++ ) {
        meshIndexes.set(i, (int)indexes.get(i));
    }
}

/**
Orders the triangles by material, as the mappings list them, with a material
and texture range for each mapping. Triangles that no mapping lists are left
out.
*/
int
_Reader3dsMeshBuilder::setTrianglesByMaterial(TriangleMesh *meshRef, _Reader3dsMaterialLibrary *materialsRef,
                                              String *outProblemRef)
{
    long numTriangles = triangles.size() / 3;
    ArrayList<long> ordered;
    ArrayList<SimpleMaterial *> meshMaterials;
    ArrayList<Image *> textures;
    ArrayList< ArrayList<int> > materialRanges;
    ArrayList< ArrayList<int> > textureRanges;
    ArrayList<int> materialRange;
    ArrayList<int> textureRange;
    /// BORROW: result of `_Reader3dsMaterialLibrary::texture`; valid in this function; never
    /// deleted here.
    Image *textureRef;
    long triangle;
    long end = 0;
    long i;
    long j;
    long k;

    ordered.ensureCapacity(3 * mappedTriangles());
    for ( i = 0; i < mappings.size(); i++ ) {
        const _Reader3dsMaterialMapping &mapping = mappings.get(i);
        meshMaterials.add(materialsRef->material(mapping.getMaterialName()));
        textureRef = materialsRef->texture(mapping.getMaterialName());
        textures.add(textureRef);
        for ( j = 0; j < mapping.getTriangles().size(); j++ ) {
            triangle = mapping.getTriangles().get(j);
            if ( triangle >= numTriangles ) {
                for ( k = 0; k < meshMaterials.size(); k++ ) {
                    delete meshMaterials.get(k);
                }
                *outProblemRef = String("3DS material \"") + mapping.getMaterialName() + "\" uses triangle " +
                    String::valueOf(triangle) + " of a mesh with " + String::valueOf(numTriangles);
                return _Reader3dsChunk::FORMAT_ERROR;
            }
            for ( k = 0; k < 3; k++ ) {
                ordered.add(triangles.get(3 * triangle + k));
            }
            end++;
        }
        materialRange.clear();
        materialRange.add((int)end);
        materialRange.add((int)i);
        materialRanges.add(materialRange);
        textureRange.clear();
        textureRange.add((int)end);
        if ( textureRef == NULL ) {
            textureRange.add(0);
        }
        else {
            textureRange.add((int)i + 1);
        }
        textureRanges.add(textureRange);
    }
    setTriangles(meshRef, ordered);
    meshRef->setMaterials(meshMaterials);
    meshRef->setOwnsMaterials(TRUE);
    meshRef->setTextures(textures);
    meshRef->setMaterialRanges(materialRanges);
    meshRef->setTextureRanges(textureRanges);
    return PERSISTENCE_OK;
}
