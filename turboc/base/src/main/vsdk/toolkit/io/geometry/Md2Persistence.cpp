#include <stdlib.h>

#include "vsdk/toolkit/io/geometry/Md2Persistence.h"

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"

/// "IDP2" as a little endian integer
static const long MD2_IDENT = 844121161L;
static const long MD2_VERSION = 8;
static const int SKIN_NAME_SIZE = 64;
static const int FRAME_NAME_SIZE = 16;
/// The size of the test pattern of a skin that cannot be read
static const int TEST_PATTERN_SIZE = 64;

// The label types, as Java names its classes (`Class.getTypeName`); the
// frames and the commands have no class
/// BORROW: string constant; never deleted.
static const char *MD2_MESH_TYPE = "vsdk.toolkit.environment.geometry.surface.Md2Mesh";
/// BORROW: string constant; never deleted.
static const char *STRING_TYPE = "java.lang.String";
/// BORROW: string constant; never deleted.
static const char *STRING_ARRAY_TYPE = "java.lang.String[]";
/// BORROW: string constant; never deleted.
static const char *VECTOR2_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd";
/// BORROW: string constant; never deleted.
static const char *VECTOR2_ARRAY_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]";
/// BORROW: string constant; never deleted.
static const char *VECTOR3_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd";
/// BORROW: string constant; never deleted.
static const char *VECTOR3_ARRAY_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]";
/// BORROW: string constant; never deleted.
static const char *INT_ARRAY_TYPE = "int[]";
/// BORROW: string constant; never deleted.
static const char *INT_MATRIX_TYPE = "int[][]";
/// BORROW: string constant; never deleted.
static const char *FRAME_TYPE = "Md2Frame";
/// BORROW: string constant; never deleted.
static const char *FRAME_ARRAY_TYPE = "Md2Frame[]";
/// BORROW: string constant; never deleted.
static const char *GL_COMMAND_TYPE = "Md2GlCommand";
/// BORROW: string constant; never deleted.
static const char *GL_COMMAND_ARRAY_TYPE = "Md2GlCommand[]";

Md2Persistence::Md2Persistence(): status(PERSISTENCE_OK), problem()
{
}

int
Md2Persistence::getStatus() const
{
    return status;
}

const String &
Md2Persistence::getProblem() const
{
    return problem;
}

void
Md2Persistence::fail(int failure, const String &message)
{
    status = failure;
    problem = message;
}

BOOLEAN
Md2Persistence::read(const char *inFileNameRef, const char *inTextureRef, Md2Mesh *outMd2MeshRef)
{
    /// OWN: deleted in this function.
    FilePersistenceElement *source;
    /// OWN: handed to list `getSkins`, deleted in this function.
    RGBImageUncompressed *skin;
    BOOLEAN read;
    String name;

    status = PERSISTENCE_OK;
    problem = "";
    if ( inFileNameRef != NULL ) {
        name = inFileNameRef;
    }
    source = inFileNameRef == NULL ? (FilePersistenceElement *)NULL :
        FilePersistenceElement::open(inFileNameRef, FilePersistenceElement::OPEN_READ);
    if ( source == NULL ) {
        fail(PERSISTENCE_IO_ERROR, String("Cannot open the MD2 file \"") + name + "\"");
        return FALSE;
    }
    skin = loadImagefile(inTextureRef);
    read = this->read(source, skin, outMd2MeshRef);
    source->close();
    delete source;
    if ( !read ) {
        // The mesh did not take the skin
        delete skin;
        if ( status == PERSISTENCE_END_OF_STREAM ) {
            fail(status, String("MD2 file \"") + name + "\" ends before its data");
        }
        else if ( status != PERSISTENCE_OK ) {
            fail(status, String("Cannot read the MD2 file \"") + name + "\"");
        }
    }
    return read;
}

BOOLEAN
Md2Persistence::read(PersistenceElement *sourceRef, Image *skin, Md2Mesh *outMd2MeshRef)
{
    BOOLEAN isMd2 = FALSE;
    long i;
    long skinCount;
    int result;

    status = PERSISTENCE_OK;
    problem = "";
    if ( sourceRef == NULL || outMd2MeshRef == NULL ) {
        fail(PERSISTENCE_INVALID_ARGUMENT, String("No MD2 data or no mesh"));
        return FALSE;
    }
    result = sourceRef->seek(0);
    if ( result == PERSISTENCE_OK ) {
        result = readHeader(sourceRef, outMd2MeshRef, &isMd2);
    }
    if ( result == PERSISTENCE_OK && !isMd2 ) {
        return FALSE;
    }
    if ( result == PERSISTENCE_OK ) {
        result = readSkinNames(sourceRef, outMd2MeshRef);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readTexCoords(sourceRef, outMd2MeshRef);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readTriangles(sourceRef, outMd2MeshRef);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readFrames(sourceRef, outMd2MeshRef);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readGlCommands(sourceRef, outMd2MeshRef);
    }
    if ( result != PERSISTENCE_OK ) {
        if ( result == PERSISTENCE_END_OF_STREAM ) {
            fail(result, String("The MD2 data end before the model"));
        }
        else {
            fail(result, String("The MD2 data cannot be read"));
        }
        return FALSE;
    }
    skinCount = outMd2MeshRef->getNumSkins() > 1 ? outMd2MeshRef->getNumSkins() : 1;
    // The image can be already a skin of the mesh
    for ( i = 0; i < outMd2MeshRef->getSkins().size(); i++ ) {
        if ( outMd2MeshRef->getSkins().get(i) == skin ) {
            outMd2MeshRef->getSkins().get(i) = NULL;
        }
    }
    outMd2MeshRef->deleteSkins();
    for ( i = 0; i < skinCount; i++ ) {
        outMd2MeshRef->getSkins().add((Image *)NULL);
    }
    outMd2MeshRef->getSkins().get(0) = skin;
    return TRUE;
}

BOOLEAN
Md2Persistence::read(const char *inFileNameRef, const char *inTextureRef, Md2Mesh *outMd2MeshRef,
                     double gammaCorrection)
{
    /// BORROW: element of a list; valid in this function; never deleted here.
    Image *skinRef;

    if ( !read(inFileNameRef, inTextureRef, outMd2MeshRef) ) {
        return FALSE;
    }
    skinRef = outMd2MeshRef->getSkins().get(0);
    if ( skinRef != NULL && RGBImageUncompressed::CLASS.isAssignableFrom(skinRef->getClass()) ) {
        ImageProcessing::gammaCorrection((RGBImageUncompressed *)skinRef, gammaCorrection);
    }
    return TRUE;
}

int
Md2Persistence::readHeader(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outIsMd2Ref)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(MD2_MESH_TYPE, "header");
    int result = readHeaderFields(dataRef, meshRef, outIsMd2Ref);

    dataRef->endLabel(labelRef);
    return result;
}

int
Md2Persistence::readHeaderFields(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outIsMd2Ref)
{
    void (Md2Mesh::*setters[15])(long value);
    long value;
    int result;
    int i;

    *outIsMd2Ref = FALSE;
    value = meshRef->getIdent();
    result = dataRef->readInt32LE(&value);
    meshRef->setIdent(value);
    if ( result == PERSISTENCE_OK ) {
        value = meshRef->getVersion();
        result = dataRef->readInt32LE(&value);
        meshRef->setVersion(value);
    }
    if ( result != PERSISTENCE_OK || meshRef->getIdent() != MD2_IDENT || meshRef->getVersion() != MD2_VERSION ) {
        return result;
    }
    setters[0] = &Md2Mesh::setSkinWidth;
    setters[1] = &Md2Mesh::setSkinHeight;
    setters[2] = &Md2Mesh::setFrameSize;
    setters[3] = &Md2Mesh::setNumSkins;
    setters[4] = &Md2Mesh::setNumVertices;
    setters[5] = &Md2Mesh::setNumTexCoords;
    setters[6] = &Md2Mesh::setNumTriangles;
    setters[7] = &Md2Mesh::setNumGlCommands;
    setters[8] = &Md2Mesh::setNumFrames;
    setters[9] = &Md2Mesh::setOffsetSkins;
    setters[10] = &Md2Mesh::setOffsetTexCoords;
    setters[11] = &Md2Mesh::setOffsetTriangles;
    setters[12] = &Md2Mesh::setOffsetFrames;
    setters[13] = &Md2Mesh::setOffsetGlCommands;
    setters[14] = &Md2Mesh::setOffsetEnd;
    for ( i = 0; i < 15 && result == PERSISTENCE_OK; i++ ) {
        value = 0;
        result = dataRef->readInt32LE(&value);
        if ( result == PERSISTENCE_OK ) {
            (meshRef->*setters[i])(value);
        }
    }
    *outIsMd2Ref = TRUE;
    return result;
}

int
Md2Persistence::readName(PersistenceElement *dataRef, int size, const char *labelRef, String *outNameRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lRef = dataRef->startLabel(STRING_TYPE, labelRef);
    String text;
    int result = dataRef->readFixedSizeAsciiString(size, &text);

    dataRef->endLabel(lRef);
    if ( result == PERSISTENCE_OK ) {
        *outNameRef = text.trim();
    }
    return result;
}

int
Md2Persistence::readSkinNames(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    String name;
    long i;
    int result = dataRef->seek(meshRef->getOffsetSkins());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    labelRef = dataRef->startLabel(STRING_ARRAY_TYPE, "skinNames");
    for ( i = 0; i < meshRef->getNumSkins() && result == PERSISTENCE_OK; i++ ) {
        result = readName(dataRef, SKIN_NAME_SIZE, "skinName", &name);
        if ( result == PERSISTENCE_OK ) {
            meshRef->getSkinNames().add(name);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

/** Pixel positions in the skin, as fractions of its size */
int
Md2Persistence::readTexCoords(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    long i;
    int result;

    meshRef->getTexCoords().clear();
    meshRef->getTexCoords().ensureCapacity(2 * meshRef->getNumTexCoords());
    result = dataRef->seek(meshRef->getOffsetTexCoords());
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    labelRef = dataRef->startLabel(VECTOR2_ARRAY_TYPE, "texCoords");
    for ( i = 0; i < meshRef->getNumTexCoords() && result == PERSISTENCE_OK; i++ ) {
        result = readTexCoord(dataRef, meshRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
Md2Persistence::readTexCoord(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(VECTOR2_TYPE, "texCoord");
    int s = 0;
    int t = 0;
    int result = dataRef->readInt16LE(&s);

    if ( result == PERSISTENCE_OK ) {
        result = dataRef->readInt16LE(&t);
    }
    dataRef->endLabel(labelRef);
    meshRef->getTexCoords().add(s / (float)meshRef->getSkinWidth());
    meshRef->getTexCoords().add(t / (float)meshRef->getSkinHeight());
    return result;
}

/**
Triangle i has its vertex indices in `triangles[2 * i]` and its texture
coordinate indices in `triangles[2 * i + 1]`.
*/
int
Md2Persistence::readTriangles(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    long i;
    int result;

    meshRef->getTriangles().clear();
    meshRef->getTriangles().ensureCapacity(2 * meshRef->getNumTriangles());
    result = dataRef->seek(meshRef->getOffsetTriangles());
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    labelRef = dataRef->startLabel(INT_MATRIX_TYPE, "triangles");
    for ( i = 0; i < meshRef->getNumTriangles() && result == PERSISTENCE_OK; i++ ) {
        result = readTriangle(dataRef, meshRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
Md2Persistence::readTriangle(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(INT_MATRIX_TYPE, "triangle");
    ArrayList<int> vertexIndices;
    ArrayList<int> texCoordIndices;
    int result = readIndices(dataRef, &vertexIndices, "vertexIndices");

    if ( result == PERSISTENCE_OK ) {
        result = readIndices(dataRef, &texCoordIndices, "texCoordIndices");
    }
    dataRef->endLabel(labelRef);
    meshRef->getTriangles().add(vertexIndices);
    meshRef->getTriangles().add(texCoordIndices);
    return result;
}

/**
C++ port note: an index above 32767 does not fit in the 16 bit `int` of
Turbo C++, and keeps its 16 bits there (an MD2 model has fewer vertices).
*/
int
Md2Persistence::readIndices(PersistenceElement *dataRef, ArrayList<int> *indicesRef, const char *labelRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lRef = dataRef->startLabel(INT_ARRAY_TYPE, labelRef);
    long value = 0;
    int result = PERSISTENCE_OK;
    int j;

    for ( j = 0; j < 3; j++ ) {
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readUInt16LE(&value);
        }
        indicesRef->add(result == PERSISTENCE_OK ? (int)value : 0);
    }
    dataRef->endLabel(lRef);
    return result;
}

int
Md2Persistence::readFrames(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lRef;
    float scale[3];
    float translate[3];
    long i;
    int result = dataRef->seek(meshRef->getOffsetFrames());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    labelRef = dataRef->startLabel(FRAME_ARRAY_TYPE, "frames");
    for ( i = 0; i < meshRef->getNumFrames() && result == PERSISTENCE_OK; i++ ) {
        lRef = dataRef->startLabel(FRAME_TYPE, "frame");
        result = readFrame(dataRef, meshRef, scale, translate);
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
Md2Persistence::readVector(PersistenceElement *dataRef, float vectorRef[3], const char *labelRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lRef = dataRef->startLabel(VECTOR3_TYPE, labelRef);
    int result = PERSISTENCE_OK;
    int k;

    for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
        result = dataRef->readFloat32LE(&vectorRef[k]);
    }
    dataRef->endLabel(lRef);
    return result;
}

int
Md2Persistence::readFrame(PersistenceElement *dataRef, Md2Mesh *meshRef, float scaleRef[3],
                          float translateRef[3])
{
    ArrayList<float> vertices;
    ArrayList<short> normalIndices;
    String name;
    int result = readVector(dataRef, scaleRef, "scale");

    if ( result == PERSISTENCE_OK ) {
        result = readVector(dataRef, translateRef, "translate");
    }
    if ( result == PERSISTENCE_OK ) {
        result = readName(dataRef, FRAME_NAME_SIZE, "name", &name);
    }
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    meshRef->getFrameNames().add(name);
    result = readVertices(dataRef, meshRef, scaleRef, translateRef, &vertices, &normalIndices);
    if ( result == PERSISTENCE_OK ) {
        meshRef->getFrameVertices().add(vertices);
        meshRef->getFrameNormalIndices().add(normalIndices);
    }
    return result;
}

int
Md2Persistence::readVertices(PersistenceElement *dataRef, Md2Mesh *meshRef, const float scaleRef[3],
                             const float translateRef[3], ArrayList<float> *verticesRef,
                             ArrayList<short> *normalIndicesRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lRef;
    int value = 0;
    long j;
    int k;
    int result = PERSISTENCE_OK;

    verticesRef->ensureCapacity(3 * meshRef->getNumVertices());
    normalIndicesRef->ensureCapacity(meshRef->getNumVertices());
    for ( j = 0; j < meshRef->getNumVertices() && result == PERSISTENCE_OK; j++ ) {
        lRef = dataRef->startLabel(VECTOR3_TYPE, "vertex");
        for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
            result = dataRef->readUInt8(&value);
            if ( result == PERSISTENCE_OK ) {
                verticesRef->add(value * scaleRef[k] + translateRef[k]);
            }
        }
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readUInt8(&value);
        }
        if ( result == PERSISTENCE_OK ) {
            normalIndicesRef->add((short)value);
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return result;
}

/**
Each command is a count of vertices, positive for a triangle strip and
negative for a fan, followed by the texture coordinates and the index of
each vertex. A count of zero ends the list.
*/
int
Md2Persistence::readGlCommands(PersistenceElement *dataRef, Md2Mesh *meshRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    BOOLEAN more = TRUE;
    int result = dataRef->seek(meshRef->getOffsetGlCommands());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    labelRef = dataRef->startLabel(GL_COMMAND_ARRAY_TYPE, "glCommands");
    while ( more && result == PERSISTENCE_OK ) {
        // Each call reads one command
        result = readGlCommand(dataRef, meshRef, &more);
    }
    dataRef->endLabel(labelRef);
    return result;
}

/**
The count of vertices is read inside the label of its command, so its sign
tells whether the command is a strip or a fan.
@param outMoreRef receives FALSE for the count of zero that ends the list
*/
int
Md2Persistence::readGlCommand(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outMoreRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(GL_COMMAND_TYPE, "glCommand");
    ArrayList<float> texCoords;
    ArrayList<int> vertIndices;
    long count = 0;
    long numVertices;
    long index = 0;
    float s = 0;
    float t = 0;
    long i;
    BOOLEAN strip;
    int result = dataRef->readInt32LE(&count);

    *outMoreRef = FALSE;
    if ( result != PERSISTENCE_OK || count == 0 ) {
        dataRef->endLabel(labelRef);
        return result;
    }
    strip = count > 0;
    numVertices = labs(count);
    texCoords.ensureCapacity(2 * numVertices);
    vertIndices.ensureCapacity(numVertices);
    for ( i = 0; i < numVertices && result == PERSISTENCE_OK; i++ ) {
        result = dataRef->readFloat32LE(&s);
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readFloat32LE(&t);
        }
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readInt32LE(&index);
        }
        if ( result == PERSISTENCE_OK ) {
            texCoords.add(s);
            texCoords.add(t);
            vertIndices.add((int)index);
        }
    }
    dataRef->endLabel(labelRef);
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    if ( strip ) {
        meshRef->getGlCmdTexCoordsStrip().add(texCoords);
        meshRef->getGlCmdVertIndexStrip().add(vertIndices);
    }
    else {
        meshRef->getGlCmdTexCoordsFan().add(texCoords);
        meshRef->getGlCmdVertIndexFan().add(vertIndices);
    }
    meshRef->getGlCmdIsStrip().add(strip);
    *outMoreRef = TRUE;
    return result;
}

/** The image of the file, a test pattern when it cannot be read; NULL without a name */
RGBImageUncompressed *
Md2Persistence::loadImagefile(const char *imageFilenameRef)
{
    /// OWN: deleted in this function, returned to the caller.
    RGBImageUncompressed *image;
    String message;

    if ( imageFilenameRef == NULL || imageFilenameRef[0] == '\0' ) {
        return NULL;
    }
    image = ImagePersistence::importRGB(File(imageFilenameRef));
    if ( image != NULL && image->getXSize() > 0 && image->getYSize() > 0 ) {
        return image;
    }
    delete image;
    message = String("Cannot read the image \"") + imageFilenameRef + "\", using a test pattern";
    Logger::reportMessage("Md2Persistence", Logger::WARNING, "loadImagefile", message);
    image = new RGBImageUncompressed();
    if ( image != NULL && image->init(TEST_PATTERN_SIZE, TEST_PATTERN_SIZE) ) {
        image->createTestPattern();
    }
    return image;
}
