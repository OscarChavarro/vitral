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
static const char *MD2_MESH_TYPE = "vsdk.toolkit.environment.geometry.surface.Md2Mesh";
static const char *STRING_TYPE = "java.lang.String";
static const char *STRING_ARRAY_TYPE = "java.lang.String[]";
static const char *VECTOR2_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Dd";
static const char *VECTOR2_ARRAY_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Dd[]";
static const char *VECTOR3_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
static const char *VECTOR3_ARRAY_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector3Dd[]";
static const char *INT_ARRAY_TYPE = "int[]";
static const char *INT_MATRIX_TYPE = "int[][]";
static const char *FRAME_TYPE = "Md2Frame";
static const char *FRAME_ARRAY_TYPE = "Md2Frame[]";
static const char *GL_COMMAND_TYPE = "Md2GlCommand";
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
Md2Persistence::read(const char *inFileName, const char *inTexture, Md2Mesh *outMd2Mesh)
{
    FilePersistenceElement *source;
    RGBImageUncompressed *skin;
    BOOLEAN read;
    String name;

    status = PERSISTENCE_OK;
    problem = "";
    if ( inFileName != NULL ) {
        name = inFileName;
    }
    source = inFileName == NULL ? (FilePersistenceElement *)NULL :
        FilePersistenceElement::open(inFileName, FilePersistenceElement::OPEN_READ);
    if ( source == NULL ) {
        fail(PERSISTENCE_IO_ERROR, String("Cannot open the MD2 file \"") + name + "\"");
        return FALSE;
    }
    skin = loadImagefile(inTexture);
    read = this->read(source, skin, outMd2Mesh);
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
Md2Persistence::read(PersistenceElement *source, Image *skin, Md2Mesh *outMd2Mesh)
{
    BOOLEAN isMd2 = FALSE;
    long i;
    long skinCount;
    int result;

    status = PERSISTENCE_OK;
    problem = "";
    if ( source == NULL || outMd2Mesh == NULL ) {
        fail(PERSISTENCE_INVALID_ARGUMENT, String("No MD2 data or no mesh"));
        return FALSE;
    }
    result = source->seek(0);
    if ( result == PERSISTENCE_OK ) {
        result = readHeader(source, outMd2Mesh, &isMd2);
    }
    if ( result == PERSISTENCE_OK && !isMd2 ) {
        return FALSE;
    }
    if ( result == PERSISTENCE_OK ) {
        result = readSkinNames(source, outMd2Mesh);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readTexCoords(source, outMd2Mesh);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readTriangles(source, outMd2Mesh);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readFrames(source, outMd2Mesh);
    }
    if ( result == PERSISTENCE_OK ) {
        result = readGlCommands(source, outMd2Mesh);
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
    skinCount = outMd2Mesh->getNumSkins() > 1 ? outMd2Mesh->getNumSkins() : 1;
    outMd2Mesh->getSkins().clear();
    for ( i = 0; i < skinCount; i++ ) {
        outMd2Mesh->getSkins().add((Image *)NULL);
    }
    outMd2Mesh->getSkins().get(0) = skin;
    return TRUE;
}

BOOLEAN
Md2Persistence::read(const char *inFileName, const char *inTexture, Md2Mesh *outMd2Mesh,
                     double gammaCorrection)
{
    Image *skin;

    if ( !read(inFileName, inTexture, outMd2Mesh) ) {
        return FALSE;
    }
    skin = outMd2Mesh->getSkins().get(0);
    if ( skin != NULL && RGBImageUncompressed::CLASS.isAssignableFrom(skin->getClass()) ) {
        ImageProcessing::gammaCorrection((RGBImageUncompressed *)skin, gammaCorrection);
    }
    return TRUE;
}

int
Md2Persistence::readHeader(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outIsMd2)
{
    PersistenceLabel *label = data->startLabel(MD2_MESH_TYPE, "header");
    int result = readHeaderFields(data, mesh, outIsMd2);

    data->endLabel(label);
    return result;
}

int
Md2Persistence::readHeaderFields(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outIsMd2)
{
    void (Md2Mesh::*setters[15])(long value);
    long value;
    int result;
    int i;

    *outIsMd2 = FALSE;
    value = mesh->getIdent();
    result = data->readInt32LE(&value);
    mesh->setIdent(value);
    if ( result == PERSISTENCE_OK ) {
        value = mesh->getVersion();
        result = data->readInt32LE(&value);
        mesh->setVersion(value);
    }
    if ( result != PERSISTENCE_OK || mesh->getIdent() != MD2_IDENT || mesh->getVersion() != MD2_VERSION ) {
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
        result = data->readInt32LE(&value);
        if ( result == PERSISTENCE_OK ) {
            (mesh->*setters[i])(value);
        }
    }
    *outIsMd2 = TRUE;
    return result;
}

int
Md2Persistence::readName(PersistenceElement *data, int size, const char *label, String *outName)
{
    PersistenceLabel *l = data->startLabel(STRING_TYPE, label);
    String text;
    int result = data->readFixedSizeAsciiString(size, &text);

    data->endLabel(l);
    if ( result == PERSISTENCE_OK ) {
        *outName = text.trim();
    }
    return result;
}

int
Md2Persistence::readSkinNames(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label;
    String name;
    long i;
    int result = data->seek(mesh->getOffsetSkins());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    label = data->startLabel(STRING_ARRAY_TYPE, "skinNames");
    for ( i = 0; i < mesh->getNumSkins() && result == PERSISTENCE_OK; i++ ) {
        result = readName(data, SKIN_NAME_SIZE, "skinName", &name);
        if ( result == PERSISTENCE_OK ) {
            mesh->getSkinNames().add(name);
        }
    }
    data->endLabel(label);
    return result;
}

/** Pixel positions in the skin, as fractions of its size */
int
Md2Persistence::readTexCoords(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label;
    long i;
    int result;

    mesh->getTexCoords().clear();
    mesh->getTexCoords().ensureCapacity(2 * mesh->getNumTexCoords());
    result = data->seek(mesh->getOffsetTexCoords());
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    label = data->startLabel(VECTOR2_ARRAY_TYPE, "texCoords");
    for ( i = 0; i < mesh->getNumTexCoords() && result == PERSISTENCE_OK; i++ ) {
        result = readTexCoord(data, mesh);
    }
    data->endLabel(label);
    return result;
}

int
Md2Persistence::readTexCoord(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label = data->startLabel(VECTOR2_TYPE, "texCoord");
    int s = 0;
    int t = 0;
    int result = data->readInt16LE(&s);

    if ( result == PERSISTENCE_OK ) {
        result = data->readInt16LE(&t);
    }
    data->endLabel(label);
    mesh->getTexCoords().add(s / (float)mesh->getSkinWidth());
    mesh->getTexCoords().add(t / (float)mesh->getSkinHeight());
    return result;
}

/**
Triangle i has its vertex indices in `triangles[2 * i]` and its texture
coordinate indices in `triangles[2 * i + 1]`.
*/
int
Md2Persistence::readTriangles(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label;
    long i;
    int result;

    mesh->getTriangles().clear();
    mesh->getTriangles().ensureCapacity(2 * mesh->getNumTriangles());
    result = data->seek(mesh->getOffsetTriangles());
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    label = data->startLabel(INT_MATRIX_TYPE, "triangles");
    for ( i = 0; i < mesh->getNumTriangles() && result == PERSISTENCE_OK; i++ ) {
        result = readTriangle(data, mesh);
    }
    data->endLabel(label);
    return result;
}

int
Md2Persistence::readTriangle(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label = data->startLabel(INT_MATRIX_TYPE, "triangle");
    ArrayList<int> vertexIndices;
    ArrayList<int> texCoordIndices;
    int result = readIndices(data, &vertexIndices, "vertexIndices");

    if ( result == PERSISTENCE_OK ) {
        result = readIndices(data, &texCoordIndices, "texCoordIndices");
    }
    data->endLabel(label);
    mesh->getTriangles().add(vertexIndices);
    mesh->getTriangles().add(texCoordIndices);
    return result;
}

/**
C++ port note: an index above 32767 does not fit in the 16 bit `int` of
Turbo C++, and keeps its 16 bits there (an MD2 model has fewer vertices).
*/
int
Md2Persistence::readIndices(PersistenceElement *data, ArrayList<int> *indices, const char *label)
{
    PersistenceLabel *l = data->startLabel(INT_ARRAY_TYPE, label);
    long value = 0;
    int result = PERSISTENCE_OK;
    int j;

    for ( j = 0; j < 3; j++ ) {
        if ( result == PERSISTENCE_OK ) {
            result = data->readUInt16LE(&value);
        }
        indices->add(result == PERSISTENCE_OK ? (int)value : 0);
    }
    data->endLabel(l);
    return result;
}

int
Md2Persistence::readFrames(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label;
    PersistenceLabel *l;
    float scale[3];
    float translate[3];
    long i;
    int result = data->seek(mesh->getOffsetFrames());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    label = data->startLabel(FRAME_ARRAY_TYPE, "frames");
    for ( i = 0; i < mesh->getNumFrames() && result == PERSISTENCE_OK; i++ ) {
        l = data->startLabel(FRAME_TYPE, "frame");
        result = readFrame(data, mesh, scale, translate);
        data->endLabel(l);
    }
    data->endLabel(label);
    return result;
}

int
Md2Persistence::readVector(PersistenceElement *data, float vector[3], const char *label)
{
    PersistenceLabel *l = data->startLabel(VECTOR3_TYPE, label);
    int result = PERSISTENCE_OK;
    int k;

    for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
        result = data->readFloat32LE(&vector[k]);
    }
    data->endLabel(l);
    return result;
}

int
Md2Persistence::readFrame(PersistenceElement *data, Md2Mesh *mesh, float scale[3],
                          float translate[3])
{
    ArrayList<float> vertices;
    ArrayList<short> normalIndices;
    String name;
    int result = readVector(data, scale, "scale");

    if ( result == PERSISTENCE_OK ) {
        result = readVector(data, translate, "translate");
    }
    if ( result == PERSISTENCE_OK ) {
        result = readName(data, FRAME_NAME_SIZE, "name", &name);
    }
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    mesh->getFrameNames().add(name);
    result = readVertices(data, mesh, scale, translate, &vertices, &normalIndices);
    if ( result == PERSISTENCE_OK ) {
        mesh->getFrameVertices().add(vertices);
        mesh->getFrameNormalIndices().add(normalIndices);
    }
    return result;
}

int
Md2Persistence::readVertices(PersistenceElement *data, Md2Mesh *mesh, const float scale[3],
                             const float translate[3], ArrayList<float> *vertices,
                             ArrayList<short> *normalIndices)
{
    PersistenceLabel *label = data->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    PersistenceLabel *l;
    int value = 0;
    long j;
    int k;
    int result = PERSISTENCE_OK;

    vertices->ensureCapacity(3 * mesh->getNumVertices());
    normalIndices->ensureCapacity(mesh->getNumVertices());
    for ( j = 0; j < mesh->getNumVertices() && result == PERSISTENCE_OK; j++ ) {
        l = data->startLabel(VECTOR3_TYPE, "vertex");
        for ( k = 0; k < 3 && result == PERSISTENCE_OK; k++ ) {
            result = data->readUInt8(&value);
            if ( result == PERSISTENCE_OK ) {
                vertices->add(value * scale[k] + translate[k]);
            }
        }
        if ( result == PERSISTENCE_OK ) {
            result = data->readUInt8(&value);
        }
        if ( result == PERSISTENCE_OK ) {
            normalIndices->add((short)value);
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    return result;
}

/**
Each command is a count of vertices, positive for a triangle strip and
negative for a fan, followed by the texture coordinates and the index of
each vertex. A count of zero ends the list.
*/
int
Md2Persistence::readGlCommands(PersistenceElement *data, Md2Mesh *mesh)
{
    PersistenceLabel *label;
    BOOLEAN more = TRUE;
    int result = data->seek(mesh->getOffsetGlCommands());

    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    label = data->startLabel(GL_COMMAND_ARRAY_TYPE, "glCommands");
    while ( more && result == PERSISTENCE_OK ) {
        // Each call reads one command
        result = readGlCommand(data, mesh, &more);
    }
    data->endLabel(label);
    return result;
}

/**
The count of vertices is read inside the label of its command, so its sign
tells whether the command is a strip or a fan.
@param outMore receives FALSE for the count of zero that ends the list
*/
int
Md2Persistence::readGlCommand(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outMore)
{
    PersistenceLabel *label = data->startLabel(GL_COMMAND_TYPE, "glCommand");
    ArrayList<float> texCoords;
    ArrayList<int> vertIndices;
    long count = 0;
    long numVertices;
    long index = 0;
    float s = 0;
    float t = 0;
    long i;
    BOOLEAN strip;
    int result = data->readInt32LE(&count);

    *outMore = FALSE;
    if ( result != PERSISTENCE_OK || count == 0 ) {
        data->endLabel(label);
        return result;
    }
    strip = count > 0;
    numVertices = labs(count);
    texCoords.ensureCapacity(2 * numVertices);
    vertIndices.ensureCapacity(numVertices);
    for ( i = 0; i < numVertices && result == PERSISTENCE_OK; i++ ) {
        result = data->readFloat32LE(&s);
        if ( result == PERSISTENCE_OK ) {
            result = data->readFloat32LE(&t);
        }
        if ( result == PERSISTENCE_OK ) {
            result = data->readInt32LE(&index);
        }
        if ( result == PERSISTENCE_OK ) {
            texCoords.add(s);
            texCoords.add(t);
            vertIndices.add((int)index);
        }
    }
    data->endLabel(label);
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    if ( strip ) {
        mesh->getGlCmdTexCoordsStrip().add(texCoords);
        mesh->getGlCmdVertIndexStrip().add(vertIndices);
    }
    else {
        mesh->getGlCmdTexCoordsFan().add(texCoords);
        mesh->getGlCmdVertIndexFan().add(vertIndices);
    }
    mesh->getGlCmdIsStrip().add(strip);
    *outMore = TRUE;
    return result;
}

/** The image of the file, a test pattern when it cannot be read; NULL without a name */
RGBImageUncompressed *
Md2Persistence::loadImagefile(const char *imageFilename)
{
    RGBImageUncompressed *image;
    String message;

    if ( imageFilename == NULL || imageFilename[0] == '\0' ) {
        return NULL;
    }
    image = ImagePersistence::importRGB(File(imageFilename));
    if ( image != NULL && image->getXSize() > 0 && image->getYSize() > 0 ) {
        return image;
    }
    delete image;
    message = String("Cannot read the image \"") + imageFilename + "\", using a test pattern";
    Logger::reportMessage("Md2Persistence", Logger::WARNING, "loadImagefile", message);
    image = new RGBImageUncompressed();
    if ( image != NULL && image->init(TEST_PATTERN_SIZE, TEST_PATTERN_SIZE) ) {
        image->createTestPattern();
    }
    return image;
}
