#include "java/io/File.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/Md2Persistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"

/// "IDP2" as a little endian integer
static const int MD2_IDENT = 844121161;
static const int MD2_VERSION = 8;
static const int SKIN_NAME_SIZE = 64;
static const int FRAME_NAME_SIZE = 16;
/// The label types of the frames and commands, which have no class
static const char* const FRAME_TYPE = "Md2Frame";
static const char* const FRAMES_TYPE = "Md2Frame[]";
static const char* const GL_COMMAND_TYPE = "Md2GlCommand";
static const char* const GL_COMMANDS_TYPE = "Md2GlCommand[]";
/// The label types of the Java classes of the entities
static const char* const MD2_MESH_TYPE =
    "vsdk.toolkit.environment.geometry.surface.Md2Mesh";
static const char* const STRING_TYPE = "java.lang.String";
static const char* const STRINGS_TYPE = "java.lang.String[]";
static const char* const VECTOR2D_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector2Dd";
static const char* const VECTORS2D_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector2Dd[]";
static const char* const VECTOR3D_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
static const char* const VECTORS3D_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector3Dd[]";
static const char* const INT_ARRAY_TYPE = "int[]";
static const char* const INT_MATRIX_TYPE = "int[][]";

Md2Persistence::Md2Persistence() : readStatus(PERSISTENCE_OK), readProblem()
{
}

int Md2Persistence::getReadStatus() const
{
    return readStatus;
}

const java::String& Md2Persistence::getReadProblem() const
{
    return readProblem;
}

void Md2Persistence::fail(int status, const java::String& problem)
{
    readStatus = status;
    readProblem = problem;
}

bool Md2Persistence::read(const java::String& inFileName,
                          const java::String& inTexture,
                          Md2Mesh* outMd2Mesh)
{
    PersistenceElement* source = FilePersistenceElement::open(
        inFileName.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        fail(PERSISTENCE_IO_ERROR, inFileName +
            " (No such file or directory)");
        return false;
    }
    Image* skin = loadImagefile(inTexture);
    bool read = this->read(source, skin, outMd2Mesh);
    source->close();
    delete source;
    if ( !read ) {
        delete skin;
    }
    if ( readStatus == PERSISTENCE_END_OF_STREAM ) {
        fail(readStatus, java::String("MD2 file \"") + inFileName +
            "\" ends before its data");
    }
    else if ( readStatus != PERSISTENCE_OK ) {
        fail(readStatus, java::String("MD2 file \"") + inFileName +
            "\" cannot be read");
    }
    return read;
}

bool Md2Persistence::read(PersistenceElement* source, Image* skin,
                          Md2Mesh* outMd2Mesh)
{
    bool isMd2 = false;
    int status;

    fail(PERSISTENCE_OK, java::String());
    status = source->seek(0);
    if ( status == PERSISTENCE_OK ) {
        status = readHeader(source, outMd2Mesh, &isMd2);
    }
    if ( status == PERSISTENCE_OK && !isMd2 ) {
        return false;
    }
    if ( status == PERSISTENCE_OK ) {
        status = readSkinNames(source, outMd2Mesh);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readTexCoords(source, outMd2Mesh);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readTriangles(source, outMd2Mesh);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readFrames(source, outMd2Mesh);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readGlCommands(source, outMd2Mesh);
    }
    if ( status != PERSISTENCE_OK ) {
        fail(status, status == PERSISTENCE_END_OF_STREAM ?
            java::String("The MD2 data end before the model") :
            java::String("The MD2 data cannot be read"));
        return false;
    }
    outMd2Mesh->getSkins().clear();
    for ( int i = 0; i < java::Math::max(outMd2Mesh->getNumSkins(), 1); i++ ) {
        outMd2Mesh->getSkins().add(nullptr);
    }
    outMd2Mesh->getSkins().set(0, skin);
    return true;
}

bool Md2Persistence::read(const java::String& inFileName,
                          const java::String& inTexture,
                          Md2Mesh* outMd2Mesh, double gammaCorrection)
{
    if ( !read(inFileName, inTexture, outMd2Mesh) ) {
        return false;
    }
    RGBImageUncompressed* rgb =
        dynamic_cast<RGBImageUncompressed*>(outMd2Mesh->getSkins().get(0));
    if ( rgb != nullptr ) {
        ImageProcessing::gammaCorrection(rgb, gammaCorrection);
    }
    return true;
}

/// Answers in `outIsMd2` false when the data are not an MD2 file of version 8
int Md2Persistence::readHeader(PersistenceElement* data, Md2Mesh* mesh,
                               bool* outIsMd2)
{
    PersistenceLabel* label = data->startLabel(MD2_MESH_TYPE, "header");
    int status = readHeaderFields(data, mesh, outIsMd2);
    data->endLabel(label);
    return status;
}

int Md2Persistence::readHeaderFields(PersistenceElement* data, Md2Mesh* mesh,
                                     bool* outIsMd2)
{
    int ident = mesh->getIdent();
    int status = data->readInt32LE(&ident);

    mesh->setIdent(ident);
    *outIsMd2 = false;
    if ( status == PERSISTENCE_OK ) {
        int version = mesh->getVersion();
        status = data->readInt32LE(&version);
        mesh->setVersion(version);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    if ( mesh->getIdent() != MD2_IDENT || mesh->getVersion() != MD2_VERSION ) {
        return PERSISTENCE_OK;
    }

    void (Md2Mesh::*setters[])(int) = {
        &Md2Mesh::setSkinWidth, &Md2Mesh::setSkinHeight, &Md2Mesh::setFrameSize,
        &Md2Mesh::setNumSkins, &Md2Mesh::setNumVertices, &Md2Mesh::setNumTexCoords,
        &Md2Mesh::setNumTriangles, &Md2Mesh::setNumGlCommands, &Md2Mesh::setNumFrames,
        &Md2Mesh::setOffsetSkins, &Md2Mesh::setOffsetTexCoords, &Md2Mesh::setOffsetTriangles,
        &Md2Mesh::setOffsetFrames, &Md2Mesh::setOffsetGlCommands, &Md2Mesh::setOffsetEnd
    };
    for ( int i = 0; i < 15 && status == PERSISTENCE_OK; i++ ) {
        int value = 0;
        status = data->readInt32LE(&value);
        if ( status == PERSISTENCE_OK ) {
            (mesh->*setters[i])(value);
        }
    }
    *outIsMd2 = status == PERSISTENCE_OK;
    return status;
}

/// A name padded with zeros, without the padding
int Md2Persistence::readName(PersistenceElement* data, int size,
                             const char* label, java::String* outName)
{
    PersistenceLabel* l = data->startLabel(STRING_TYPE, label);
    java::String text;
    int status = data->readFixedSizeAsciiString(size, &text);
    data->endLabel(l);
    *outName = text.trim();
    return status;
}

int Md2Persistence::readSkinNames(PersistenceElement* data, Md2Mesh* mesh)
{
    int status = data->seek(mesh->getOffsetSkins());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    PersistenceLabel* label = data->startLabel(STRINGS_TYPE, "skinNames");
    for ( int i = 0; i < mesh->getNumSkins() && status == PERSISTENCE_OK; i++ ) {
        java::String name;
        status = readName(data, SKIN_NAME_SIZE, "skinName", &name);
        if ( status == PERSISTENCE_OK ) {
            mesh->getSkinNames().add(name);
        }
    }
    data->endLabel(label);
    return status;
}

/// Pixel positions in the skin, as fractions of its size
int Md2Persistence::readTexCoords(PersistenceElement* data, Md2Mesh* mesh)
{
    mesh->getTexCoords().clear();
    mesh->getTexCoords().ensureCapacity(2L * java::Math::max(mesh->getNumTexCoords(), 0));
    for ( int i = 0; i < 2 * mesh->getNumTexCoords(); i++ ) {
        mesh->getTexCoords().add(0.0f);
    }
    int status = data->seek(mesh->getOffsetTexCoords());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    PersistenceLabel* label = data->startLabel(VECTORS2D_TYPE, "texCoords");
    for ( int i = 0; i < mesh->getNumTexCoords() && status == PERSISTENCE_OK;
          i++ ) {
        PersistenceLabel* l = data->startLabel(VECTOR2D_TYPE, "texCoord");
        int s = 0;
        int t = 0;
        status = data->readInt16LE(&s);
        if ( status == PERSISTENCE_OK ) {
            status = data->readInt16LE(&t);
        }
        if ( status == PERSISTENCE_OK ) {
            mesh->getTexCoords().set(2 * i, s / (float)mesh->getSkinWidth());
            mesh->getTexCoords().set(2 * i + 1, t / (float)mesh->getSkinHeight());
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    return status;
}

/**
Triangle i has its vertex indices in `triangles[2 * i]` and its texture
coordinate indices in `triangles[2 * i + 1]`.
*/
int Md2Persistence::readTriangles(PersistenceElement* data, Md2Mesh* mesh)
{
    mesh->getTriangles().clear();
    for ( int i = 0; i < 2 * mesh->getNumTriangles(); i++ ) {
        java::ArrayList<int> row;
        row.add(0);
        row.add(0);
        row.add(0);
        mesh->getTriangles().add(row);
    }
    int status = data->seek(mesh->getOffsetTriangles());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    PersistenceLabel* label = data->startLabel(INT_MATRIX_TYPE, "triangles");
    for ( int i = 0; i < mesh->getNumTriangles() && status == PERSISTENCE_OK;
          i++ ) {
        PersistenceLabel* l = data->startLabel(INT_MATRIX_TYPE, "triangle");
        status = readIndices(data, mesh->getTriangles().get(2 * i),
            "vertexIndices");
        if ( status == PERSISTENCE_OK ) {
            status = readIndices(data, mesh->getTriangles().get(2 * i + 1),
                "texCoordIndices");
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    return status;
}

int Md2Persistence::readIndices(PersistenceElement* data,
                                java::ArrayList<int>& indices,
                                const char* label)
{
    PersistenceLabel* l = data->startLabel(INT_ARRAY_TYPE, label);
    int status = PERSISTENCE_OK;
    for ( int j = 0; j < 3 && status == PERSISTENCE_OK; j++ ) {
        int index = 0;
        status = data->readUInt16LE(&index);
        if ( status == PERSISTENCE_OK ) {
            indices.set(j, index);
        }
    }
    data->endLabel(l);
    return status;
}

int Md2Persistence::readFrames(PersistenceElement* data, Md2Mesh* mesh)
{
    float scale[3];
    float translate[3];

    int status = data->seek(mesh->getOffsetFrames());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    PersistenceLabel* label = data->startLabel(FRAMES_TYPE, "frames");
    for ( int i = 0; i < mesh->getNumFrames() && status == PERSISTENCE_OK; i++ ) {
        PersistenceLabel* l = data->startLabel(FRAME_TYPE, "frame");
        status = readFrame(data, mesh, scale, translate);
        data->endLabel(l);
    }
    data->endLabel(label);
    return status;
}

int Md2Persistence::readVector(PersistenceElement* data, float vector[3],
                               const char* label)
{
    PersistenceLabel* l = data->startLabel(VECTOR3D_TYPE, label);
    int status = PERSISTENCE_OK;
    for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
        status = data->readFloat32LE(&vector[k]);
    }
    data->endLabel(l);
    return status;
}

int Md2Persistence::readFrame(PersistenceElement* data, Md2Mesh* mesh,
                              float scale[3], float translate[3])
{
    java::ArrayList<float> vertices;
    java::ArrayList<short> normalIndices;
    java::String name;

    vertices.ensureCapacity(3L * java::Math::max(mesh->getNumVertices(), 0));
    normalIndices.ensureCapacity(java::Math::max(mesh->getNumVertices(), 0));
    int status = readVector(data, scale, "scale");
    if ( status == PERSISTENCE_OK ) {
        status = readVector(data, translate, "translate");
    }
    if ( status == PERSISTENCE_OK ) {
        status = readName(data, FRAME_NAME_SIZE, "name", &name);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    mesh->getFrameNames().add(name);
    PersistenceLabel* label = data->startLabel(VECTORS3D_TYPE, "vertices");
    for ( int j = 0; j < mesh->getNumVertices() && status == PERSISTENCE_OK;
          j++ ) {
        PersistenceLabel* l = data->startLabel(VECTOR3D_TYPE, "vertex");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            int coordinate = 0;
            status = data->readUInt8(&coordinate);
            if ( status == PERSISTENCE_OK ) {
                vertices.add(coordinate * scale[k] + translate[k]);
            }
        }
        if ( status == PERSISTENCE_OK ) {
            int normalIndex = 0;
            status = data->readUInt8(&normalIndex);
            if ( status == PERSISTENCE_OK ) {
                normalIndices.add((short)normalIndex);
            }
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    if ( status == PERSISTENCE_OK ) {
        mesh->getFrameVertices().add(vertices);
        mesh->getFrameNormalIndices().add(normalIndices);
    }
    return status;
}

/**
Each command is a count of vertices, positive for a triangle strip and
negative for a fan, followed by the texture coordinates and the index of
each vertex. A count of zero ends the list.
*/
int Md2Persistence::readGlCommands(PersistenceElement* data, Md2Mesh* mesh)
{
    int status = data->seek(mesh->getOffsetGlCommands());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    PersistenceLabel* label = data->startLabel(GL_COMMANDS_TYPE,
        "glCommands");
    bool more = true;
    while ( status == PERSISTENCE_OK && more ) {
        // Each call reads one command
        status = readGlCommand(data, mesh, &more);
    }
    data->endLabel(label);
    return status;
}

/**
The count of vertices is read inside the label of its command, so its
sign tells whether the command is a strip or a fan.
@param outMore receives false for the count of zero that ends the list
*/
int Md2Persistence::readGlCommand(PersistenceElement* data, Md2Mesh* mesh,
                                  bool* outMore)
{
    PersistenceLabel* label = data->startLabel(GL_COMMAND_TYPE, "glCommand");
    int count = 0;
    int status = data->readInt32LE(&count);

    *outMore = false;
    if ( status != PERSISTENCE_OK || count == 0 ) {
        data->endLabel(label);
        return status;
    }
    bool strip = count > 0;
    int numVertices = java::Math::abs(count);
    java::ArrayList<float> texCoords;
    java::ArrayList<int> vertIndices;

    for ( int i = 0; i < numVertices && status == PERSISTENCE_OK; i++ ) {
        float s = 0.0f;
        float t = 0.0f;
        int vertIndex = 0;
        status = data->readFloat32LE(&s);
        if ( status == PERSISTENCE_OK ) {
            status = data->readFloat32LE(&t);
        }
        if ( status == PERSISTENCE_OK ) {
            status = data->readInt32LE(&vertIndex);
        }
        if ( status == PERSISTENCE_OK ) {
            texCoords.add(s);
            texCoords.add(t);
            vertIndices.add(vertIndex);
        }
    }
    if ( status == PERSISTENCE_OK ) {
        (strip ? mesh->getGlCmdTexCoordsStrip() : mesh->getGlCmdTexCoordsFan())
            .add(texCoords);
        (strip ? mesh->getGlCmdVertIndexStrip() : mesh->getGlCmdVertIndexFan())
            .add(vertIndices);
        mesh->getGlCmdIsStrip().add(strip);
        *outMore = true;
    }
    data->endLabel(label);
    return status;
}

/// The image of the file, a test pattern when it cannot be read
Image* Md2Persistence::loadImagefile(const java::String& imageFilename)
{
    if ( imageFilename.isEmpty() ) {
        return nullptr;
    }
    RGBImageUncompressed* image =
        ImagePersistence::importRGB(java::File(imageFilename));
    if ( image != nullptr && image->getXSize() > 0 &&
         image->getYSize() > 0 ) {
        return image;
    }
    delete image;
    Logger::reportMessage(java::String(), Logger::WARNING,
        "Md2Persistence.loadImagefile", java::String("Cannot read the image \"") +
        imageFilename + "\", using a test pattern");
    RGBImageUncompressed* pattern = new RGBImageUncompressed();
    pattern->init(64, 64);
    pattern->createTestPattern();
    return pattern;
}
