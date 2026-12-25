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
static const char *TRIANGLE_MESH_TYPE = "vsdk.toolkit.environment.geometry.surface.TriangleMesh";
static const char *VECTOR3_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
static const char *VECTOR3_ARRAY_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector3Dd[]";
static const char *VECTOR2_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Dd";
static const char *VECTOR2_ARRAY_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Dd[]";
static const char *INT_ARRAY_TYPE = "int[]";
static const char *INT_MATRIX_TYPE = "int[][]";

_Reader3dsMeshBuilder::_Reader3dsMeshBuilder(): positions(), uvs(), triangles(), mappings()
{
}

int
_Reader3dsMeshBuilder::read(const _Reader3dsChunk &meshChunk, _Reader3dsMaterialLibrary *materials,
                            TriangleMesh *outMesh, String *outProblem)
{
    _Reader3dsMeshBuilder builder;
    PersistenceElement *data = meshChunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(TRIANGLE_MESH_TYPE, "triangleMesh");
    result = meshChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = meshChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK ) {
            result = builder.readSubChunk(chunk);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = meshChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    return builder.build(materials, outMesh, outProblem);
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
_Reader3dsMeshBuilder::readFloats(PersistenceElement *data, int count, ArrayList<double> *values)
{
    float value;
    int result = PERSISTENCE_OK;
    int k;

    for ( k = 0; k < count && result == PERSISTENCE_OK; k++ ) {
        value = 0;
        result = data->readFloat32LE(&value);
        values->add(value);
    }
    return result;
}

/// A count, and that many vertices of three coordinates
int
_Reader3dsMeshBuilder::readVertices(const _Reader3dsChunk &chunk, ArrayList<double> *outPositions)
{
    PersistenceElement *data = chunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *vertexLabel;
    long count = 0;
    long i;
    int result;

    label = data->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    result = data->readUInt16LE(&count);
    outPositions->clear();
    if ( result == PERSISTENCE_OK ) {
        outPositions->ensureCapacity(3 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        vertexLabel = data->startLabel(VECTOR3_TYPE, "vertex");
        result = readFloats(data, 3, outPositions);
        data->endLabel(vertexLabel);
    }
    data->endLabel(label);
    return result;
}

/// A count, and that many texture coordinates (u, v)
int
_Reader3dsMeshBuilder::readTexCoords(const _Reader3dsChunk &chunk, ArrayList<double> *outUvs)
{
    PersistenceElement *data = chunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *texCoordLabel;
    long count = 0;
    long i;
    int result;

    label = data->startLabel(VECTOR2_ARRAY_TYPE, "texCoords");
    result = data->readUInt16LE(&count);
    outUvs->clear();
    if ( result == PERSISTENCE_OK ) {
        outUvs->ensureCapacity(2 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        texCoordLabel = data->startLabel(VECTOR2_TYPE, "texCoord");
        result = readFloats(data, 2, outUvs);
        data->endLabel(texCoordLabel);
    }
    data->endLabel(label);
    return result;
}

/**
A count, that many faces (three vertex indices and a word of flags, which is
ignored) and the sub-chunks that give the material of the faces.
*/
int
_Reader3dsMeshBuilder::readTriangleList(const _Reader3dsChunk &chunk)
{
    PersistenceElement *data = chunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk subChunk;
    _Reader3dsMaterialMapping mapping;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(INT_MATRIX_TYPE, "faces");
    result = readFaces(chunk);
    if ( result == PERSISTENCE_OK ) {
        result = chunk.hasSubChunk(&more);
    }
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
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
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = chunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}

int
_Reader3dsMeshBuilder::readFaces(const _Reader3dsChunk &chunk)
{
    PersistenceElement *data = chunk.getData();
    PersistenceLabel *faceLabel;
    long count = 0;
    long index;
    long flags;
    long i;
    int k;
    int result;

    result = data->readUInt16LE(&count);
    triangles.clear();
    if ( result == PERSISTENCE_OK ) {
        triangles.ensureCapacity(3 * count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        faceLabel = data->startLabel(INT_ARRAY_TYPE, "face");
        for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
            index = 0;
            result = data->readUInt16LE(&index);
            triangles.add(index);
        }
        flags = 0;
        if ( result == PERSISTENCE_OK ) {
            result = data->readUInt16LE(&flags);
        }
        data->endLabel(faceLabel);
    }
    return result;
}

int
_Reader3dsMeshBuilder::build(_Reader3dsMaterialLibrary *materials, TriangleMesh *mesh,
                             String *outProblem)
{
    int numVertices = (int)(positions.size() / 3);
    long i;
    int result;

    mesh->initVertexPositionsArray(numVertices);
    mesh->initVertexNormalsArray();
    mesh->initVertexUvsArray();
    ArrayList<double> &meshPositions = mesh->getVertexPositions();
    for ( i = 0; i < 3L * numVertices; i++ ) {
        meshPositions.set(i, positions.get(i));
    }
    ArrayList<double> &meshUvs = mesh->getVertexUvs();
    for ( i = 0; i < uvs.size() && i < 2L * numVertices; i++ ) {
        meshUvs.set(i, uvs.get(i));
    }
    if ( mappedTriangles() == 0 ) {
        setTriangles(mesh, triangles);
    }
    else {
        result = setTrianglesByMaterial(mesh, materials, outProblem);
        if ( result != PERSISTENCE_OK ) {
            return result;
        }
    }
    mesh->calculateNormals();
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
_Reader3dsMeshBuilder::setTriangles(TriangleMesh *mesh, const ArrayList<long> &indexes)
{
    long i;

    mesh->initTriangleArrays((int)(indexes.size() / 3));
    ArrayList<int> &meshIndexes = mesh->getTriangleIndexes();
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
_Reader3dsMeshBuilder::setTrianglesByMaterial(TriangleMesh *mesh, _Reader3dsMaterialLibrary *materials,
                                              String *outProblem)
{
    long numTriangles = triangles.size() / 3;
    ArrayList<long> ordered;
    ArrayList<SimpleMaterial *> meshMaterials;
    ArrayList<Image *> textures;
    ArrayList< ArrayList<int> > materialRanges;
    ArrayList< ArrayList<int> > textureRanges;
    ArrayList<int> materialRange;
    ArrayList<int> textureRange;
    Image *texture;
    long triangle;
    long end = 0;
    long i;
    long j;
    long k;

    ordered.ensureCapacity(3 * mappedTriangles());
    for ( i = 0; i < mappings.size(); i++ ) {
        const _Reader3dsMaterialMapping &mapping = mappings.get(i);
        meshMaterials.add(materials->material(mapping.getMaterialName()));
        texture = materials->texture(mapping.getMaterialName());
        textures.add(texture);
        for ( j = 0; j < mapping.getTriangles().size(); j++ ) {
            triangle = mapping.getTriangles().get(j);
            if ( triangle >= numTriangles ) {
                for ( k = 0; k < meshMaterials.size(); k++ ) {
                    delete meshMaterials.get(k);
                }
                *outProblem = String("3DS material \"") + mapping.getMaterialName() + "\" uses triangle " +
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
        if ( texture == NULL ) {
            textureRange.add(0);
        }
        else {
            textureRange.add((int)i + 1);
        }
        textureRanges.add(textureRange);
    }
    setTriangles(mesh, ordered);
    mesh->setMaterials(meshMaterials);
    mesh->setOwnsMaterials(TRUE);
    mesh->setTextures(textures);
    mesh->setMaterialRanges(materialRanges);
    mesh->setTextureRanges(textureRanges);
    return PERSISTENCE_OK;
}
