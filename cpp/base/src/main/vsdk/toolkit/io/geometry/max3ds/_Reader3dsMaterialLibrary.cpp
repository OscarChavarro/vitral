#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/// The size of the test pattern of a texture that cannot be read
static const int TEST_PATTERN_SIZE = 64;

// The label types, as Java names its classes
/// BORROW: string constant; never deleted.
static const char* const MATERIAL_TYPE =
    "vsdk.toolkit.environment.material.SimpleMaterial";
/// BORROW: string constant; never deleted.
static const char* const COLOR_TYPE = "vsdk.toolkit.common.color.ColorRgb";
/// BORROW: string constant; never deleted.
static const char* const INTEGER_TYPE = "java.lang.Integer";
/// BORROW: string constant; never deleted.
static const char* const STRING_TYPE = "java.lang.String";
/// BORROW: string constant; never deleted.
static const char* const IMAGE_TYPE = "vsdk.toolkit.media.image.Image";

/// Light green, with white highlights, as the materials of imported bodies
static SimpleMaterial defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(true);
}

_Reader3dsMaterialLibrary::_Reader3dsMaterialLibrary(
    const TextureImages& textureImages, SimpleScene* sceneRef) :
    textureImages(textureImages), sceneRef(sceneRef), materials(),
    textureFilenames(), images(), bumpMapReported(false),
    secondTextureReported(false)
{
}

_Reader3dsMaterialLibrary::~_Reader3dsMaterialLibrary()
{
    for ( long i = 0; i < materials.size(); i++ ) {
        delete materials.get(i);
    }
}

_Reader3dsMaterialLibrary::TextureImages
_Reader3dsMaterialLibrary::folderImages(const java::String& folder)
{
    return [folder](const java::String& filename) -> Image* {
        java::String path = folder + "/" + filename.toLowerCase();
        /// OWN: deleted in this function, returned to the caller.
        RGBImageUncompressed* image =
            ImagePersistence::importRGB(java::File(path));
        if ( image != nullptr && image->getXSize() > 0 &&
             image->getYSize() > 0 ) {
            return image;
        }
        delete image;
        Logger::reportMessage(java::String(), Logger::WARNING,
            "Reader3ds.loadImage", java::String("Cannot read the image \"") +
            path + "\", using a test pattern");
        /// OWN: returned to the caller.
        RGBImageUncompressed* pattern = new RGBImageUncompressed();
        pattern->init(TEST_PATTERN_SIZE, TEST_PATTERN_SIZE);
        pattern->createTestPattern();
        return pattern;
    };
}

int _Reader3dsMaterialLibrary::read(const _Reader3dsChunk& materialChunk)
{
    SimpleMaterial material = SimpleMaterial().withDoubleSided(false);
    java::String textureFilename;
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = materialChunk.getData();
    bool more = false;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(MATERIAL_TYPE, "material");
    int status = materialChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = materialChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK ) {
            status = readProperty(chunk, &material, &textureFilename);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( status == PERSISTENCE_OK ) {
            status = materialChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    if ( status == PERSISTENCE_OK ) {
        materials.add(new SimpleMaterial(material));
        textureFilenames.add(textureFilename);
    }
    return status;
}

int _Reader3dsMaterialLibrary::readProperty(const _Reader3dsChunk& chunk,
                                            SimpleMaterial* materialRef,
                                            java::String* textureFilenameRef)
{
    int status = PERSISTENCE_OK;
    java::String name;
    ColorRgb color;
    int percentage = 0;

    switch ( chunk.getId() ) {
      case _Reader3dsChunk::ID_MATERIAL_NAME:
        status = readName(chunk, &name);
        *materialRef = materialRef->withName(name);
        break;
      case _Reader3dsChunk::ID_MATERIAL_AMBIENT:
        status = readColor(chunk, "ambient", &color);
        *materialRef = materialRef->withAmbient(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_DIFFUSE:
        status = readColor(chunk, "diffuse", &color);
        *materialRef = materialRef->withDiffuse(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_SPECULAR:
        status = readColor(chunk, "specular", &color);
        *materialRef = materialRef->withSpecular(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_SHININESS:
        status = readPercentage(chunk, "shininess", &percentage);
        *materialRef = materialRef->withPhongExponent(percentage);
        break;
      case _Reader3dsChunk::ID_MATERIAL_TRANSPARENCY:
        status = readPercentage(chunk, "transparency", &percentage);
        if ( percentage > 100 ) {
            percentage = 100;
        }
        if ( percentage > 0 ) {
            *materialRef = materialRef->withOpacity(1.0 - percentage / 100.0);
        }
        break;
      case _Reader3dsChunk::ID_MATERIAL_TWO_SIDED:
        *materialRef = materialRef->withDoubleSided(true);
        break;
      case _Reader3dsChunk::ID_MATERIAL_TEXTURE1:
        status = readMapFilename(chunk, textureFilenameRef);
        break;
      case _Reader3dsChunk::ID_MATERIAL_BUMP_MAP:
        bumpMapReported = reportOnce(bumpMapReported, "bump maps");
        break;
      case _Reader3dsChunk::ID_MATERIAL_TEXTURE2:
        secondTextureReported = reportOnce(secondTextureReported,
            "second texture maps");
        break;
      default:
        break;
    }
    return status;
}

SimpleMaterial* _Reader3dsMaterialLibrary::material(
    const java::String& name) const
{
    int index = indexOf(name);
    return new SimpleMaterial(index >= 0 ? *materials.get(index) :
        defaultMaterial());
}

Image* _Reader3dsMaterialLibrary::texture(const java::String& name)
{
    int index = indexOf(name);
    if ( index < 0 || !textureImages ) {
        return nullptr;
    }
    const java::String& filename = textureFilenames.get(index);
    if ( filename.isEmpty() ) {
        return nullptr;
    }
    if ( !images.containsKey(filename) ) {
        /// BORROW: result of `Function::apply`; valid in this function; never deleted here.
        Image* imageRef = textureImages.apply(filename);
        if ( imageRef != nullptr ) {
            sceneRef->addImage(imageRef);
        }
        images.put(filename, imageRef);
    }
    return *images.get(filename);
}

int _Reader3dsMaterialLibrary::indexOf(const java::String& name) const
{
    for ( long i = 0; i < materials.size(); i++ ) {
        if ( name.equals(materials.get(i)->getName()) ) {
            return (int)i;
        }
    }
    return -1;
}

bool _Reader3dsMaterialLibrary::reportOnce(bool reported, const char* featureRef)
{
    if ( !reported ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "Reader3ds.read", java::String("The ") + featureRef +
            " of the materials are not imported.");
    }
    return true;
}

int _Reader3dsMaterialLibrary::readName(const _Reader3dsChunk& chunk,
                                        java::String* outNameRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = chunk.getData()->startLabel(STRING_TYPE, "name");
    int status = chunk.getData()->readAsciiString(outNameRef);
    chunk.getData()->endLabel(labelRef);
    return status;
}

/// Color of a color chunk: black when it has no color sub-chunk
int _Reader3dsMaterialLibrary::readColor(const _Reader3dsChunk& colorChunk,
                                         const char* roleRef, ColorRgb* outColorRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = colorChunk.getData();
    bool more = false;

    *outColorRef = ColorRgb();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(COLOR_TYPE, roleRef);
    int status = colorChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = colorChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.getId() == _Reader3dsChunk::ID_COLOR_BYTES ) {
            int rgb[3] = {0, 0, 0};
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel* lRef = dataRef->startLabel(COLOR_TYPE, "color");
            for ( int i = 0; i < 3 && status == PERSISTENCE_OK; i++ ) {
                status = dataRef->readUInt8(&rgb[i]);
            }
            dataRef->endLabel(lRef);
            *outColorRef = ColorRgb(rgb[0] / 255.0, rgb[1] / 255.0,
                rgb[2] / 255.0);
        }
        else if ( status == PERSISTENCE_OK &&
                  chunk.getId() == _Reader3dsChunk::ID_COLOR_FLOAT ) {
            float rgb[3] = {0, 0, 0};
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel* lRef = dataRef->startLabel(COLOR_TYPE, "color");
            for ( int i = 0; i < 3 && status == PERSISTENCE_OK; i++ ) {
                status = dataRef->readFloat32LE(&rgb[i]);
            }
            dataRef->endLabel(lRef);
            *outColorRef = ColorRgb(rgb[0], rgb[1], rgb[2]);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( status == PERSISTENCE_OK ) {
            status = colorChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}

/// Percentage of a chunk: 0 when it has no percentage sub-chunk
int _Reader3dsMaterialLibrary::readPercentage(
    const _Reader3dsChunk& percentageChunk, const char* roleRef,
    int* outPercentageRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = percentageChunk.getData();
    bool more = false;

    *outPercentageRef = 0;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(INTEGER_TYPE, roleRef);
    int status = percentageChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = percentageChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.getId() == _Reader3dsChunk::ID_PERCENTAGE ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel* lRef = dataRef->startLabel(INTEGER_TYPE,
                "percentage");
            status = dataRef->readUInt16LE(outPercentageRef);
            dataRef->endLabel(lRef);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( status == PERSISTENCE_OK ) {
            status = percentageChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}

int _Reader3dsMaterialLibrary::readMapFilename(
    const _Reader3dsChunk& mapChunk, java::String* outFilenameRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = mapChunk.getData();
    bool more = false;

    *outFilenameRef = java::String();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(IMAGE_TYPE, "textureMap");
    int status = mapChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel* chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = mapChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.getId() == _Reader3dsChunk::ID_MATERIAL_MAP_FILENAME ) {
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel* lRef = dataRef->startLabel(STRING_TYPE, "filename");
            status = dataRef->readAsciiString(outFilenameRef);
            dataRef->endLabel(lRef);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( status == PERSISTENCE_OK ) {
            status = mapChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}
