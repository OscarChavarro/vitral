#ifndef __READER_MIT_SCENE__
#define __READER_MIT_SCENE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Image;
class NormalMap;
class SimpleBody;
class SimpleMaterial;
class SimpleScene;

// Reader of the MIT 6.837 scene format as extended by VITRAL. Relative resource
// files (textures, bump maps, altimetry, OBJ models, cubemap faces) are looked
// up from the scene file's directory first and then from the working directory.
// Textures and normal maps are scene resources shared by the bodies using them.
class ReaderMitScene {
    // C++ port note: the lambdas of importEnvironment (see the .cpp)
private:
    String sceneDirectory;
    // Euler angles of the last `rotation` line, applied to each later primitive.
    double yaw;
    double pitch;
    double roll;
    /// BORROW: texture owned by the scene of the current import, or null; valid until the import
    /// ends.
    Image* currentTextureRef;
    /// BORROW: normal map owned by the scene of the current import, or null; valid until the import
    /// ends.
    NormalMap* currentNormalMapRef;
    ArrayList<String> texturePaths;
    /// BORROW: elements owned by the scene of the current import; valid until the import ends.
    ArrayList<Image*> textures;
    ArrayList<String> normalMapKeys;
    /// BORROW: elements owned by the scene of the current import; valid until the import ends.
    ArrayList<NormalMap*> normalMaps;

    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    void resetState(const char* fileNameRef);
    BOOLEAN hasRotation() const;
    // Resolved path of a relative resource, or the path as given when missing.
    String resolveResource(const String& path) const;
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    /// BORROW (return): image owned by the scene, or null when it can not be read; never deleted by
    /// the caller.
    Image* loadTexture(const String& path, SimpleScene* sceneRef);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    /// BORROW (return): normal map owned by the scene, or null when it can not be read; never
    /// deleted by the caller.
    NormalMap* loadNormalMap(const String& path, const Vector3Dd& scale,
        SimpleScene* sceneRef);
public:
    // C++ port note: public for MitSceneImportContext, the class that holds
    // the lambdas of importEnvironment (see the .cpp).
    // Applies the current rotation about the body's origin.
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    void applyRotation(SimpleBody* bodyRef) const;
    // Applies the current rotation, texture and normal map.
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    void dressBody(SimpleBody* bodyRef) const;
private:
    // Moves the bodies of an OBJ file into the scene, placed by the current
    // rotation, the translation and a uniform scale; false when unreadable.
    /// BORROW: `fallbackMaterialRef`, `sceneRef`: valid during the call; never deleted here.
    BOOLEAN importObj(const String& path, const Vector3Dd& translation,
        double uniformScale, const SimpleMaterial* fallbackMaterialRef, SimpleScene* sceneRef) const;
public:
    ReaderMitScene();
    virtual ~ReaderMitScene() {}

    /// BORROW: `fileNameRef`: kept in attribute `fileNameRef` (see its owner); never deleted here.
    /// BORROW: `outSceneRef`: kept in attribute `outSceneRef` (see its owner); never deleted here.
    void importEnvironment(const char* fileNameRef, SimpleScene* outSceneRef);
};

#endif
