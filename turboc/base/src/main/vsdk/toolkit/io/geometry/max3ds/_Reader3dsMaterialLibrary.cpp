#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/// The size of the test pattern of a texture that cannot be read
static const int TEST_PATTERN_SIZE = 64;

// The label types, as Java names its classes
/// BORROW: string constant; never deleted.
static const char *MATERIAL_TYPE = "vsdk.toolkit.environment.material.SimpleMaterial";
/// BORROW: string constant; never deleted.
static const char *COLOR_TYPE = "vsdk.toolkit.common.color.ColorRgb";
/// BORROW: string constant; never deleted.
static const char *INTEGER_TYPE = "java.lang.Integer";
/// BORROW: string constant; never deleted.
static const char *STRING_TYPE = "java.lang.String";
/// BORROW: string constant; never deleted.
static const char *IMAGE_TYPE = "vsdk.toolkit.media.image.Image";

/// Light green, with white highlights, as the materials of imported bodies
static SimpleMaterial
defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(TRUE);
}

_Reader3dsFolderImages::_Reader3dsFolderImages(const String &folder): folder(folder)
{
}

Image *
_Reader3dsFolderImages::apply(const String &filename)
{
    String path = folder + "/" + filename.toLowerCase();
    /// OWN: deleted in this function, returned to the caller.
    RGBImageUncompressed *image = ImagePersistence::importRGB(File(path));

    if ( image != NULL && image->getXSize() > 0 && image->getYSize() > 0 ) {
        return image;
    }
    delete image;
    Logger::reportMessage("Reader3ds", Logger::WARNING, "loadImage",
        String("Cannot read the image \"") + path + "\", using a test pattern");
    image = new RGBImageUncompressed();
    if ( image != NULL && image->init(TEST_PATTERN_SIZE, TEST_PATTERN_SIZE) ) {
        image->createTestPattern();
    }
    return image;
}

_Reader3dsMaterialLibrary::_Reader3dsMaterialLibrary(
    Function<const String &, Image *> *textureImagesRef, SimpleScene *sceneRef):
    textureImagesRef(textureImagesRef), sceneRef(sceneRef), materials(), textureFilenames(), images(),
    bumpMapReported(FALSE), secondTextureReported(FALSE)
{
}

_Reader3dsMaterialLibrary::~_Reader3dsMaterialLibrary()
{
    long i;

    for ( i = 0; i < materials.size(); i++ ) {
        delete materials.get(i);
    }
}

int
_Reader3dsMaterialLibrary::read(const _Reader3dsChunk &materialChunk)
{
    SimpleMaterial material = SimpleMaterial().withDoubleSided(FALSE);
    String textureFilename;
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = materialChunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    labelRef = dataRef->startLabel(MATERIAL_TYPE, "material");
    result = materialChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = materialChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK ) {
            result = readProperty(chunk, &material, &textureFilename);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = materialChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    if ( result == PERSISTENCE_OK ) {
        materials.add(new SimpleMaterial(material));
        textureFilenames.add(textureFilename);
    }
    return result;
}

int
_Reader3dsMaterialLibrary::readProperty(const _Reader3dsChunk &chunk, SimpleMaterial *materialRef,
                                        String *textureFilenameRef)
{
    int result = PERSISTENCE_OK;
    String name;
    ColorRgb color;
    long percentage = 0;

    if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_NAME ) {
        result = readName(chunk, &name);
        *materialRef = materialRef->withName(name);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_AMBIENT ) {
        result = readColor(chunk, "ambient", &color);
        *materialRef = materialRef->withAmbient(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_DIFFUSE ) {
        result = readColor(chunk, "diffuse", &color);
        *materialRef = materialRef->withDiffuse(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_SPECULAR ) {
        result = readColor(chunk, "specular", &color);
        *materialRef = materialRef->withSpecular(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_SHININESS ) {
        result = readPercentage(chunk, "shininess", &percentage);
        *materialRef = materialRef->withPhongExponent((double)percentage);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TRANSPARENCY ) {
        result = readPercentage(chunk, "transparency", &percentage);
        if ( percentage > 100 ) {
            percentage = 100;
        }
        if ( percentage > 0 ) {
            *materialRef = materialRef->withOpacity(1.0 - percentage / 100.0);
        }
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TWO_SIDED ) {
        *materialRef = materialRef->withDoubleSided(TRUE);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TEXTURE1 ) {
        result = readMapFilename(chunk, textureFilenameRef);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_BUMP_MAP ) {
        bumpMapReported = reportOnce(bumpMapReported, "bump maps");
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TEXTURE2 ) {
        secondTextureReported = reportOnce(secondTextureReported, "second texture maps");
    }
    return result;
}

SimpleMaterial *
_Reader3dsMaterialLibrary::material(const String &name) const
{
    int index = indexOf(name);

    if ( index >= 0 ) {
        return new SimpleMaterial(*materials.get(index));
    }
    return new SimpleMaterial(defaultMaterial());
}

Image *
_Reader3dsMaterialLibrary::texture(const String &name)
{
    int index = indexOf(name);
    /// OWN: handed to list `images`.
    Image *image;

    if ( index < 0 || textureImagesRef == NULL ) {
        return NULL;
    }
    const String &filename = textureFilenames.get(index);
    if ( filename.isEmpty() ) {
        return NULL;
    }
    if ( !images.containsKey(filename) ) {
        image = textureImagesRef->apply(filename);
        if ( image != NULL ) {
            sceneRef->addImage(image);
        }
        images.put(filename, image);
    }
    return *images.get(filename);
}

int
_Reader3dsMaterialLibrary::indexOf(const String &name) const
{
    long i;

    for ( i = 0; i < materials.size(); i++ ) {
        if ( name.equals(materials.get(i)->getName()) ) {
            return (int)i;
        }
    }
    return -1;
}

BOOLEAN
_Reader3dsMaterialLibrary::reportOnce(BOOLEAN reported, const char *featureRef)
{
    if ( !reported ) {
        Logger::reportMessage("Reader3ds", Logger::WARNING, "read",
            String("The ") + featureRef + " of the materials are not imported.");
    }
    return TRUE;
}

int
_Reader3dsMaterialLibrary::readName(const _Reader3dsChunk &chunk, String *outNameRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = chunk.getData()->startLabel(STRING_TYPE, "name");
    int result = chunk.getData()->readAsciiString(outNameRef);

    chunk.getData()->endLabel(labelRef);
    return result;
}

int
_Reader3dsMaterialLibrary::readColorBytes(PersistenceElement *dataRef, ColorRgb *outColorRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(COLOR_TYPE, "color");
    int rgb[3];
    int result = PERSISTENCE_OK;
    int i;

    for ( i = 0; i < 3; i++ ) {
        rgb[i] = 0;
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readUInt8(&rgb[i]);
        }
    }
    dataRef->endLabel(labelRef);
    *outColorRef = ColorRgb(rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0);
    return result;
}

int
_Reader3dsMaterialLibrary::readColorFloats(PersistenceElement *dataRef, ColorRgb *outColorRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = dataRef->startLabel(COLOR_TYPE, "color");
    float rgb[3];
    int result = PERSISTENCE_OK;
    int i;

    for ( i = 0; i < 3; i++ ) {
        rgb[i] = 0;
        if ( result == PERSISTENCE_OK ) {
            result = dataRef->readFloat32LE(&rgb[i]);
        }
    }
    dataRef->endLabel(labelRef);
    *outColorRef = ColorRgb(rgb[0], rgb[1], rgb[2]);
    return result;
}

/// Color of a color chunk: black when it has no color sub-chunk
int
_Reader3dsMaterialLibrary::readColor(const _Reader3dsChunk &colorChunk, const char *roleRef,
                                     ColorRgb *outColorRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = colorChunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outColorRef = ColorRgb();
    labelRef = dataRef->startLabel(COLOR_TYPE, roleRef);
    result = colorChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = colorChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_COLOR_BYTES ) {
            result = readColorBytes(dataRef, outColorRef);
        }
        else if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_COLOR_FLOAT ) {
            result = readColorFloats(dataRef, outColorRef);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = colorChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

/// Percentage of a chunk: 0 when it has no percentage sub-chunk
int
_Reader3dsMaterialLibrary::readPercentage(const _Reader3dsChunk &percentageChunk, const char *roleRef,
                                          long *outPercentageRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = percentageChunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *valueLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outPercentageRef = 0;
    labelRef = dataRef->startLabel(INTEGER_TYPE, roleRef);
    result = percentageChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = percentageChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_PERCENTAGE ) {
            valueLabelRef = dataRef->startLabel(INTEGER_TYPE, "percentage");
            result = dataRef->readUInt16LE(outPercentageRef);
            dataRef->endLabel(valueLabelRef);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = percentageChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}

int
_Reader3dsMaterialLibrary::readMapFilename(const _Reader3dsChunk &mapChunk, String *outFilenameRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = mapChunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *chunkLabelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *nameLabelRef;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outFilenameRef = "";
    labelRef = dataRef->startLabel(IMAGE_TYPE, "textureMap");
    result = mapChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabelRef = dataRef->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = mapChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MATERIAL_MAP_FILENAME ) {
            nameLabelRef = dataRef->startLabel(STRING_TYPE, "filename");
            result = dataRef->readAsciiString(outFilenameRef);
            dataRef->endLabel(nameLabelRef);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        dataRef->endLabel(chunkLabelRef);
        if ( result == PERSISTENCE_OK ) {
            result = mapChunk.hasSubChunk(&more);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}
