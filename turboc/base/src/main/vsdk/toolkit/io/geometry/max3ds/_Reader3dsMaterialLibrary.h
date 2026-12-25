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
    /// OWN (return): new image; the caller deletes it.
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
    @param textureImagesRef gives a new image of a texture map from the name of
    its file (not owned); NULL for no textures
    @param sceneRef receives the images of the texture maps
    */
    /// BORROW: `textureImagesRef`: kept in attribute `textureImagesRef` (see its owner); never
    /// deleted here.
    /// BORROW: `sceneRef`: scene of the caller, which receives and owns the images; must outlive
    /// this library.
    _Reader3dsMaterialLibrary(Function<const String &, Image *> *textureImagesRef, SimpleScene *sceneRef);
    ~_Reader3dsMaterialLibrary();

    int read(const _Reader3dsChunk &materialChunk);

    /// A copy of the material with the name, or of the default material
    /// OWN (return): new object; the caller deletes it.
    SimpleMaterial *material(const String &name) const;

    /// The texture image of the material with the name, or NULL
    /// BORROW (return): image owned by the scene, or null; never deleted by the caller.
    Image *texture(const String &name);

private:
    /// BORROW: function of the caller, or null; must outlive this library; never deleted here.
    Function<const String &, Image *> *textureImagesRef;
    /// BORROW: scene of the caller, which receives and owns the images; must outlive this library.
    SimpleScene *sceneRef;
    /// OWN: elements deleted in `_Reader3dsMaterialLibrary::~_Reader3dsMaterialLibrary`.
    ArrayList<SimpleMaterial *> materials;
    ArrayList<String> textureFilenames;
    /// BORROW: elements owned by the scene that received them with `addImage`; null for an image
    /// not found.
    HashMap<String, Image *> images;
    BOOLEAN bumpMapReported;
    BOOLEAN secondTextureReported;

    _Reader3dsMaterialLibrary(const _Reader3dsMaterialLibrary &other);
    _Reader3dsMaterialLibrary &operator=(const _Reader3dsMaterialLibrary &other);

    /// BORROW: `materialRef`, `textureFilenameRef`: valid during the call; never deleted here.
    int readProperty(const _Reader3dsChunk &chunk, SimpleMaterial *materialRef, String *textureFilenameRef);
    int indexOf(const String &name) const;
    /// BORROW: `featureRef`: valid during the call; never deleted here.
    BOOLEAN reportOnce(BOOLEAN reported, const char *featureRef);
    /// BORROW: `outNameRef`: valid during the call; never deleted here.
    static int readName(const _Reader3dsChunk &chunk, String *outNameRef);
    /// BORROW: `roleRef`, `outColorRef`: valid during the call; never deleted here.
    static int readColor(const _Reader3dsChunk &colorChunk, const char *roleRef, ColorRgb *outColorRef);
    /// BORROW: `dataRef`, `outColorRef`: valid during the call; never deleted here.
    static int readColorBytes(PersistenceElement *dataRef, ColorRgb *outColorRef);
    /// BORROW: `dataRef`, `outColorRef`: valid during the call; never deleted here.
    static int readColorFloats(PersistenceElement *dataRef, ColorRgb *outColorRef);
    /// BORROW: `roleRef`, `outPercentageRef`: valid during the call; never deleted here.
    static int readPercentage(const _Reader3dsChunk &percentageChunk, const char *roleRef,
                              long *outPercentageRef);
    /// BORROW: `outFilenameRef`: valid during the call; never deleted here.
    static int readMapFilename(const _Reader3dsChunk &mapChunk, String *outFilenameRef);
};

#endif
