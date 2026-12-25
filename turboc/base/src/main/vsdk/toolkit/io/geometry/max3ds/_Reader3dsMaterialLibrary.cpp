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
static const char *MATERIAL_TYPE = "vsdk.toolkit.environment.material.SimpleMaterial";
static const char *COLOR_TYPE = "vsdk.toolkit.common.color.ColorRgb";
static const char *INTEGER_TYPE = "java.lang.Integer";
static const char *STRING_TYPE = "java.lang.String";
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
    Function<const String &, Image *> *textureImages, SimpleScene *scene):
    textureImages(textureImages), scene(scene), materials(), textureFilenames(), images(),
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
    PersistenceElement *data = materialChunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    label = data->startLabel(MATERIAL_TYPE, "material");
    result = materialChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = materialChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK ) {
            result = readProperty(chunk, &material, &textureFilename);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = materialChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    if ( result == PERSISTENCE_OK ) {
        materials.add(new SimpleMaterial(material));
        textureFilenames.add(textureFilename);
    }
    return result;
}

int
_Reader3dsMaterialLibrary::readProperty(const _Reader3dsChunk &chunk, SimpleMaterial *material,
                                        String *textureFilename)
{
    int result = PERSISTENCE_OK;
    String name;
    ColorRgb color;
    long percentage = 0;

    if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_NAME ) {
        result = readName(chunk, &name);
        *material = material->withName(name);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_AMBIENT ) {
        result = readColor(chunk, "ambient", &color);
        *material = material->withAmbient(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_DIFFUSE ) {
        result = readColor(chunk, "diffuse", &color);
        *material = material->withDiffuse(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_SPECULAR ) {
        result = readColor(chunk, "specular", &color);
        *material = material->withSpecular(color);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_SHININESS ) {
        result = readPercentage(chunk, "shininess", &percentage);
        *material = material->withPhongExponent((double)percentage);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TRANSPARENCY ) {
        result = readPercentage(chunk, "transparency", &percentage);
        if ( percentage > 100 ) {
            percentage = 100;
        }
        if ( percentage > 0 ) {
            *material = material->withOpacity(1.0 - percentage / 100.0);
        }
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TWO_SIDED ) {
        *material = material->withDoubleSided(TRUE);
    }
    else if ( chunk.getId() == _Reader3dsChunk::ID_MATERIAL_TEXTURE1 ) {
        result = readMapFilename(chunk, textureFilename);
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
    Image *image;

    if ( index < 0 || textureImages == NULL ) {
        return NULL;
    }
    const String &filename = textureFilenames.get(index);
    if ( filename.isEmpty() ) {
        return NULL;
    }
    if ( !images.containsKey(filename) ) {
        image = textureImages->apply(filename);
        if ( image != NULL ) {
            scene->addImage(image);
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
_Reader3dsMaterialLibrary::reportOnce(BOOLEAN reported, const char *feature)
{
    if ( !reported ) {
        Logger::reportMessage("Reader3ds", Logger::WARNING, "read",
            String("The ") + feature + " of the materials are not imported.");
    }
    return TRUE;
}

int
_Reader3dsMaterialLibrary::readName(const _Reader3dsChunk &chunk, String *outName)
{
    PersistenceLabel *label = chunk.getData()->startLabel(STRING_TYPE, "name");
    int result = chunk.getData()->readAsciiString(outName);

    chunk.getData()->endLabel(label);
    return result;
}

int
_Reader3dsMaterialLibrary::readColorBytes(PersistenceElement *data, ColorRgb *outColor)
{
    PersistenceLabel *label = data->startLabel(COLOR_TYPE, "color");
    int rgb[3];
    int result = PERSISTENCE_OK;
    int i;

    for ( i = 0; i < 3; i++ ) {
        rgb[i] = 0;
        if ( result == PERSISTENCE_OK ) {
            result = data->readUInt8(&rgb[i]);
        }
    }
    data->endLabel(label);
    *outColor = ColorRgb(rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0);
    return result;
}

int
_Reader3dsMaterialLibrary::readColorFloats(PersistenceElement *data, ColorRgb *outColor)
{
    PersistenceLabel *label = data->startLabel(COLOR_TYPE, "color");
    float rgb[3];
    int result = PERSISTENCE_OK;
    int i;

    for ( i = 0; i < 3; i++ ) {
        rgb[i] = 0;
        if ( result == PERSISTENCE_OK ) {
            result = data->readFloat32LE(&rgb[i]);
        }
    }
    data->endLabel(label);
    *outColor = ColorRgb(rgb[0], rgb[1], rgb[2]);
    return result;
}

/// Color of a color chunk: black when it has no color sub-chunk
int
_Reader3dsMaterialLibrary::readColor(const _Reader3dsChunk &colorChunk, const char *role,
                                     ColorRgb *outColor)
{
    PersistenceElement *data = colorChunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outColor = ColorRgb();
    label = data->startLabel(COLOR_TYPE, role);
    result = colorChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = colorChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_COLOR_BYTES ) {
            result = readColorBytes(data, outColor);
        }
        else if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_COLOR_FLOAT ) {
            result = readColorFloats(data, outColor);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = colorChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}

/// Percentage of a chunk: 0 when it has no percentage sub-chunk
int
_Reader3dsMaterialLibrary::readPercentage(const _Reader3dsChunk &percentageChunk, const char *role,
                                          long *outPercentage)
{
    PersistenceElement *data = percentageChunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    PersistenceLabel *valueLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outPercentage = 0;
    label = data->startLabel(INTEGER_TYPE, role);
    result = percentageChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = percentageChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_PERCENTAGE ) {
            valueLabel = data->startLabel(INTEGER_TYPE, "percentage");
            result = data->readUInt16LE(outPercentage);
            data->endLabel(valueLabel);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = percentageChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}

int
_Reader3dsMaterialLibrary::readMapFilename(const _Reader3dsChunk &mapChunk, String *outFilename)
{
    PersistenceElement *data = mapChunk.getData();
    PersistenceLabel *label;
    PersistenceLabel *chunkLabel;
    PersistenceLabel *nameLabel;
    _Reader3dsChunk chunk;
    BOOLEAN more = FALSE;
    int result;

    *outFilename = "";
    label = data->startLabel(IMAGE_TYPE, "textureMap");
    result = mapChunk.hasSubChunk(&more);
    while ( result == PERSISTENCE_OK && more ) {
        chunkLabel = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        result = mapChunk.nextSubChunk(&chunk);
        if ( result == PERSISTENCE_OK && chunk.getId() == _Reader3dsChunk::ID_MATERIAL_MAP_FILENAME ) {
            nameLabel = data->startLabel(STRING_TYPE, "filename");
            result = data->readAsciiString(outFilename);
            data->endLabel(nameLabel);
        }
        if ( result == PERSISTENCE_OK ) {
            result = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( result == PERSISTENCE_OK ) {
            result = mapChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return result;
}
