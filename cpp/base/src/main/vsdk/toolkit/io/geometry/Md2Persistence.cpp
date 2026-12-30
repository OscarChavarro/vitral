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
/// BORROW: string constant; never deleted.
static const char* const FRAME_TYPE = "Md2Frame";
/// BORROW: string constant; never deleted.
static const char* const FRAMES_TYPE = "Md2Frame[]";
/// BORROW: string constant; never deleted.
static const char* const GL_COMMAND_TYPE = "Md2GlCommand";
/// BORROW: string constant; never deleted.
static const char* const GL_COMMANDS_TYPE = "Md2GlCommand[]";
/// The label types of the Java classes of the entities
/// BORROW: string constant; never deleted.
static const char* const MD2_MESH_TYPE =
    "vsdk.toolkit.environment.geometry.surface.Md2Mesh";
/// BORROW: string constant; never deleted.
static const char* const STRING_TYPE = "java.lang.String";
/// BORROW: string constant; never deleted.
static const char* const STRINGS_TYPE = "java.lang.String[]";
/// BORROW: string constant; never deleted.
static const char* const VECTOR2D_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd";
/// BORROW: string constant; never deleted.
static const char* const VECTORS2D_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd[]";
/// BORROW: string constant; never deleted.
static const char* const VECTOR3D_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd";
/// BORROW: string constant; never deleted.
static const char* const VECTORS3D_TYPE =
    "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd[]";
/// BORROW: string constant; never deleted.
static const char* const INT_ARRAY_TYPE = "int[]";
/// BORROW: string constant; never deleted.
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
                          Md2Mesh* outMd2MeshRef)
{
    /// OWN: deleted in this function.
    PersistenceElement* source = FilePersistenceElement::open(
        inFileName.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        fail(PERSISTENCE_IO_ERROR, inFileName +
            " (No such file or directory)");
        return false;
    }
    /// OWN: handed to the mesh when it is read, or else deleted in this function; may be null.
    Image* skin = loadImagefile(inTexture);
    bool read = this->read(source, skin, outMd2MeshRef);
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

bool Md2Persistence::read(PersistenceElement* sourceRef, Image* skin,
                          Md2Mesh* outMd2MeshRef)
{
    bool isMd2 = false;
    int status;

    fail(PERSISTENCE_OK, java::String());
    status = sourceRef->seek(0);
    if ( status == PERSISTENCE_OK ) {
        status = readHeader(sourceRef, outMd2MeshRef, &isMd2);
    }
    if ( status == PERSISTENCE_OK && !isMd2 ) {
        return false;
    }
    if ( status == PERSISTENCE_OK ) {
        status = readSkinNames(sourceRef, outMd2MeshRef);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readTexCoords(sourceRef, outMd2MeshRef);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readTriangles(sourceRef, outMd2MeshRef);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readFrames(sourceRef, outMd2MeshRef);
    }
    if ( status == PERSISTENCE_OK ) {
        status = readGlCommands(sourceRef, outMd2MeshRef);
    }
    if ( status != PERSISTENCE_OK ) {
        fail(status, status == PERSISTENCE_END_OF_STREAM ?
            java::String("The MD2 data end before the model") :
            java::String("The MD2 data cannot be read"));
        return false;
    }
    // The image can be already a skin of the mesh
    for ( int i = 0; i < outMd2MeshRef->getSkins().size(); i++ ) {
        if ( outMd2MeshRef->getSkins().get(i) == skin ) {
            outMd2MeshRef->getSkins().set(i, nullptr);
        }
    }
    outMd2MeshRef->deleteSkins();
    for ( int i = 0; i < java::Math::max(outMd2MeshRef->getNumSkins(), 1); i++ ) {
        outMd2MeshRef->getSkins().add(nullptr);
    }
    outMd2MeshRef->getSkins().set(0, skin);
    return true;
}

bool Md2Persistence::read(const java::String& inFileName,
                          const java::String& inTexture,
                          Md2Mesh* outMd2MeshRef, double gammaCorrection)
{
    if ( !read(inFileName, inTexture, outMd2MeshRef) ) {
        return false;
    }
    /// BORROW: element of a list; valid in this function; never deleted here.
    RGBImageUncompressed* rgbRef =
        dynamic_cast<RGBImageUncompressed*>(outMd2MeshRef->getSkins().get(0));
    if ( rgbRef != nullptr ) {
        ImageProcessing::gammaCorrection(rgbRef, gammaCorrection);
    }
    return true;
}

/// Answers in `outIsMd2Ref` false when the data are not an MD2 file of version 8
int Md2Persistence::readHeader(PersistenceElement* dataRef, Md2Mesh* meshRef,
                               bool* outIsMd2Ref)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(MD2_MESH_TYPE, "header");
    int status = readHeaderFields(dataRef, meshRef, outIsMd2Ref);
    dataRef->endLabel(labelRef);
    return status;
}

int Md2Persistence::readHeaderFields(PersistenceElement* dataRef, Md2Mesh* meshRef,
                                     bool* outIsMd2Ref)
{
    int ident = meshRef->getIdent();
    int status = dataRef->readInt32LE(&ident);

    meshRef->setIdent(ident);
    *outIsMd2Ref = false;
    if ( status == PERSISTENCE_OK ) {
        int version = meshRef->getVersion();
        status = dataRef->readInt32LE(&version);
        meshRef->setVersion(version);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    if ( meshRef->getIdent() != MD2_IDENT || meshRef->getVersion() != MD2_VERSION ) {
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
        status = dataRef->readInt32LE(&value);
        if ( status == PERSISTENCE_OK ) {
            (meshRef->*setters[i])(value);
        }
    }
    *outIsMd2Ref = status == PERSISTENCE_OK;
    return status;
}

/// A name padded with zeros, without the padding
int Md2Persistence::readName(PersistenceElement* dataRef, int size,
                             const char* labelRef, java::String* outNameRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* lRef = dataRef->startLabel(STRING_TYPE, labelRef);
    java::String text;
    int status = dataRef->readFixedSizeAsciiString(size, &text);
    dataRef->endLabel(lRef);
    *outNameRef = text.trim();
    return status;
}

int Md2Persistence::readSkinNames(PersistenceElement* dataRef, Md2Mesh* meshRef)
{
    int status = dataRef->seek(meshRef->getOffsetSkins());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(STRINGS_TYPE, "skinNames");
    for ( int i = 0; i < meshRef->getNumSkins() && status == PERSISTENCE_OK; i++ ) {
        java::String name;
        status = readName(dataRef, SKIN_NAME_SIZE, "skinName", &name);
        if ( status == PERSISTENCE_OK ) {
            meshRef->getSkinNames().add(name);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}

/// Pixel positions in the skin, as fractions of its size
int Md2Persistence::readTexCoords(PersistenceElement* dataRef, Md2Mesh* meshRef)
{
    meshRef->getTexCoords().clear();
    meshRef->getTexCoords().ensureCapacity(2L * java::Math::max(meshRef->getNumTexCoords(), 0));
    for ( int i = 0; i < 2 * meshRef->getNumTexCoords(); i++ ) {
        meshRef->getTexCoords().add(0.0f);
    }
    int status = dataRef->seek(meshRef->getOffsetTexCoords());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(VECTORS2D_TYPE, "texCoords");
    for ( int i = 0; i < meshRef->getNumTexCoords() && status == PERSISTENCE_OK;
          i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(VECTOR2D_TYPE, "texCoord");
        int s = 0;
        int t = 0;
        status = dataRef->readInt16LE(&s);
        if ( status == PERSISTENCE_OK ) {
            status = dataRef->readInt16LE(&t);
        }
        if ( status == PERSISTENCE_OK ) {
            meshRef->getTexCoords().set(2 * i, s / (float)meshRef->getSkinWidth());
            meshRef->getTexCoords().set(2 * i + 1, t / (float)meshRef->getSkinHeight());
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return status;
}

/**
Triangle i has its vertex indices in `triangles[2 * i]` and its texture
coordinate indices in `triangles[2 * i + 1]`.
*/
int Md2Persistence::readTriangles(PersistenceElement* dataRef, Md2Mesh* meshRef)
{
    meshRef->getTriangles().clear();
    for ( int i = 0; i < 2 * meshRef->getNumTriangles(); i++ ) {
        java::ArrayList<int> row;
        row.add(0);
        row.add(0);
        row.add(0);
        meshRef->getTriangles().add(row);
    }
    int status = dataRef->seek(meshRef->getOffsetTriangles());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(INT_MATRIX_TYPE, "triangles");
    for ( int i = 0; i < meshRef->getNumTriangles() && status == PERSISTENCE_OK;
          i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(INT_MATRIX_TYPE, "triangle");
        status = readIndices(dataRef, meshRef->getTriangles().get(2 * i),
            "vertexIndices");
        if ( status == PERSISTENCE_OK ) {
            status = readIndices(dataRef, meshRef->getTriangles().get(2 * i + 1),
                "texCoordIndices");
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return status;
}

int Md2Persistence::readIndices(PersistenceElement* dataRef,
                                java::ArrayList<int>& indices,
                                const char* labelRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* lRef = dataRef->startLabel(INT_ARRAY_TYPE, labelRef);
    int status = PERSISTENCE_OK;
    for ( int j = 0; j < 3 && status == PERSISTENCE_OK; j++ ) {
        int index = 0;
        status = dataRef->readUInt16LE(&index);
        if ( status == PERSISTENCE_OK ) {
            indices.set(j, index);
        }
    }
    dataRef->endLabel(lRef);
    return status;
}

int Md2Persistence::readFrames(PersistenceElement* dataRef, Md2Mesh* meshRef)
{
    float scale[3];
    float translate[3];

    int status = dataRef->seek(meshRef->getOffsetFrames());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(FRAMES_TYPE, "frames");
    for ( int i = 0; i < meshRef->getNumFrames() && status == PERSISTENCE_OK; i++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(FRAME_TYPE, "frame");
        status = readFrame(dataRef, meshRef, scale, translate);
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    return status;
}

int Md2Persistence::readVector(PersistenceElement* dataRef, float vectorRef[3],
                               const char* labelRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* lRef = dataRef->startLabel(VECTOR3D_TYPE, labelRef);
    int status = PERSISTENCE_OK;
    for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
        status = dataRef->readFloat32LE(&vectorRef[k]);
    }
    dataRef->endLabel(lRef);
    return status;
}

int Md2Persistence::readFrame(PersistenceElement* dataRef, Md2Mesh* meshRef,
                              float scaleRef[3], float translateRef[3])
{
    java::ArrayList<float> vertices;
    java::ArrayList<short> normalIndices;
    java::String name;

    vertices.ensureCapacity(3L * java::Math::max(meshRef->getNumVertices(), 0));
    normalIndices.ensureCapacity(java::Math::max(meshRef->getNumVertices(), 0));
    int status = readVector(dataRef, scaleRef, "scale");
    if ( status == PERSISTENCE_OK ) {
        status = readVector(dataRef, translateRef, "translate");
    }
    if ( status == PERSISTENCE_OK ) {
        status = readName(dataRef, FRAME_NAME_SIZE, "name", &name);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    meshRef->getFrameNames().add(name);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(VECTORS3D_TYPE, "vertices");
    for ( int j = 0; j < meshRef->getNumVertices() && status == PERSISTENCE_OK;
          j++ ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* lRef = dataRef->startLabel(VECTOR3D_TYPE, "vertex");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            int coordinate = 0;
            status = dataRef->readUInt8(&coordinate);
            if ( status == PERSISTENCE_OK ) {
                vertices.add(coordinate * scaleRef[k] + translateRef[k]);
            }
        }
        if ( status == PERSISTENCE_OK ) {
            int normalIndex = 0;
            status = dataRef->readUInt8(&normalIndex);
            if ( status == PERSISTENCE_OK ) {
                normalIndices.add((short)normalIndex);
            }
        }
        dataRef->endLabel(lRef);
    }
    dataRef->endLabel(labelRef);
    if ( status == PERSISTENCE_OK ) {
        meshRef->getFrameVertices().add(vertices);
        meshRef->getFrameNormalIndices().add(normalIndices);
    }
    return status;
}

/**
Each command is a count of vertices, positive for a triangle strip and
negative for a fan, followed by the texture coordinates and the index of
each vertex. A count of zero ends the list.
*/
int Md2Persistence::readGlCommands(PersistenceElement* dataRef, Md2Mesh* meshRef)
{
    int status = dataRef->seek(meshRef->getOffsetGlCommands());
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(GL_COMMANDS_TYPE,
        "glCommands");
    bool more = true;
    while ( status == PERSISTENCE_OK && more ) {
        // Each call reads one command
        status = readGlCommand(dataRef, meshRef, &more);
    }
    dataRef->endLabel(labelRef);
    return status;
}

/**
The count of vertices is read inside the label of its command, so its
sign tells whether the command is a strip or a fan.
@param outMoreRef receives false for the count of zero that ends the list
*/
int Md2Persistence::readGlCommand(PersistenceElement* dataRef, Md2Mesh* meshRef,
                                  bool* outMoreRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(GL_COMMAND_TYPE, "glCommand");
    int count = 0;
    int status = dataRef->readInt32LE(&count);

    *outMoreRef = false;
    if ( status != PERSISTENCE_OK || count == 0 ) {
        dataRef->endLabel(labelRef);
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
        status = dataRef->readFloat32LE(&s);
        if ( status == PERSISTENCE_OK ) {
            status = dataRef->readFloat32LE(&t);
        }
        if ( status == PERSISTENCE_OK ) {
            status = dataRef->readInt32LE(&vertIndex);
        }
        if ( status == PERSISTENCE_OK ) {
            texCoords.add(s);
            texCoords.add(t);
            vertIndices.add(vertIndex);
        }
    }
    if ( status == PERSISTENCE_OK ) {
        (strip ? meshRef->getGlCmdTexCoordsStrip() : meshRef->getGlCmdTexCoordsFan())
            .add(texCoords);
        (strip ? meshRef->getGlCmdVertIndexStrip() : meshRef->getGlCmdVertIndexFan())
            .add(vertIndices);
        meshRef->getGlCmdIsStrip().add(strip);
        *outMoreRef = true;
    }
    dataRef->endLabel(labelRef);
    return status;
}

/// The image of the file, a test pattern when it cannot be read
Image* Md2Persistence::loadImagefile(const java::String& imageFilename)
{
    if ( imageFilename.isEmpty() ) {
        return nullptr;
    }
    /// OWN: deleted in this function, returned to the caller.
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
    /// OWN: returned to the caller.
    RGBImageUncompressed* pattern = new RGBImageUncompressed();
    pattern->init(64, 64);
    pattern->createTestPattern();
    return pattern;
}
