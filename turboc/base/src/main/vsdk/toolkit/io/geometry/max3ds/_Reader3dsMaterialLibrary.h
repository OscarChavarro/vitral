#ifndef ___READER_3DS_MAT_LIBRARY__
#define ___READER_3DS_MAT_LIBRARY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/function/Function.h"

class ColorRgb;
class PersistenceElement;
class Image;
class SimpleMaterial;
class SimpleScene;
class _Reader3dsChunk;

/**
The images of the folder of a file, as Java's
`_Reader3dsMaterialLibrary.folderImages` gives them. Texture maps of 3DS
files name their images in upper case, as DOS did; the images are looked
for in lower case. An image that cannot be read is replaced by a test
pattern.
*/
class _Reader3dsFolderImages : public Function<const String &, Image *> {
public:
    explicit _Reader3dsFolderImages(const String &folder);
    virtual Image *apply(const String &filename);

private:
    String folder;
};

/**
The materials of a 3DS file, read from its `_Reader3dsChunk::ID_MATERIAL`
chunks, and the images of their texture maps, which are asked for the first
time a mesh uses them.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMaterialLibrary`.
C++ port notes: the operations answer a `PersistenceStatus` (Java throws an
`IOException`); the library owns its materials and gives copies of them;
the images of the texture maps are given to the scene, which owns them
(`SimpleScene::addImage`). The function that gives them is an object
(`_Reader3dsFolderImages` for a folder), as C++98 has no lambdas.
*/
class _Reader3dsMaterialLibrary {
public:
    /**
    @param textureImages gives a new image of a texture map from the name of
    its file (not owned); NULL for no textures
    @param scene receives the images of the texture maps
    */
    _Reader3dsMaterialLibrary(Function<const String &, Image *> *textureImages, SimpleScene *scene);
    ~_Reader3dsMaterialLibrary();

    int read(const _Reader3dsChunk &materialChunk);

    /// A copy of the material with the name, or of the default material
    SimpleMaterial *material(const String &name) const;

    /// The texture image of the material with the name, or NULL
    Image *texture(const String &name);

private:
    Function<const String &, Image *> *textureImages;
    SimpleScene *scene;
    ArrayList<SimpleMaterial *> materials;
    ArrayList<String> textureFilenames;
    HashMap<String, Image *> images;
    BOOLEAN bumpMapReported;
    BOOLEAN secondTextureReported;

    _Reader3dsMaterialLibrary(const _Reader3dsMaterialLibrary &other);
    _Reader3dsMaterialLibrary &operator=(const _Reader3dsMaterialLibrary &other);

    int readProperty(const _Reader3dsChunk &chunk, SimpleMaterial *material, String *textureFilename);
    int indexOf(const String &name) const;
    BOOLEAN reportOnce(BOOLEAN reported, const char *feature);
    static int readName(const _Reader3dsChunk &chunk, String *outName);
    static int readColor(const _Reader3dsChunk &colorChunk, const char *role, ColorRgb *outColor);
    static int readColorBytes(PersistenceElement *data, ColorRgb *outColor);
    static int readColorFloats(PersistenceElement *data, ColorRgb *outColor);
    static int readPercentage(const _Reader3dsChunk &percentageChunk, const char *role,
                              long *outPercentage);
    static int readMapFilename(const _Reader3dsChunk &mapChunk, String *outFilename);
};

#endif
