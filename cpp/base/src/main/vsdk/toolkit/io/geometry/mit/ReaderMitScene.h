#ifndef __READER_MIT_SCENE__
#define __READER_MIT_SCENE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
class Image;
class NormalMap;
class SimpleBody;
class SimpleMaterial;
class SimpleScene;

// Reader of the MIT 6.837 scene format as extended by VITRAL. Relative resource
// files (textures, bump maps, altimetry, OBJ models, cubemap faces, sphere maps) are looked
// up from the scene file's directory first and then from the working directory.
// Textures and normal maps are scene resources shared by the bodies using them.
class ReaderMitScene {
private:
    java::String sceneDirectory;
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
    java::ArrayList<java::String> texturePaths;
    /// BORROW: elements owned by the scene of the current import; valid until the import ends.
    java::ArrayList<Image*> textures;
    java::ArrayList<java::String> normalMapKeys;
    /// BORROW: elements owned by the scene of the current import; valid until the import ends.
    java::ArrayList<NormalMap*> normalMaps;

    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    void resetState(const char* fileNameRef);
    // Replaces the geometry of a body by a cube of voxels that fills it, as the
    // volume command of the Scene Editor; false if it is not finite, or if it
    // fills no voxel (as the solids without a containment test).
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    static bool voxelize(SimpleBody* bodyRef, int voxelsPerAxis);
    bool hasRotation() const;
    // Resolved path of a relative resource, or the path as given when missing.
    java::String resolveResource(const java::String& path) const;
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    /// BORROW (return): image owned by the scene, or null when it can not be read; never deleted by
    /// the caller.
    Image* loadTexture(const java::String& path, SimpleScene* sceneRef);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    /// BORROW (return): normal map owned by the scene, or null when it can not be read; never
    /// deleted by the caller.
    NormalMap* loadNormalMap(const java::String& path, const Vector3Dd& scale,
        SimpleScene* sceneRef);
    // Applies the current rotation about the body's origin.
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    void applyRotation(SimpleBody* bodyRef) const;
    // Applies the current rotation, texture and normal map.
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    void dressBody(SimpleBody* bodyRef) const;
    // Moves the bodies of an OBJ file into the scene, placed by the current
    // rotation, the translation and a uniform scale; false when unreadable.
    /// BORROW: `fallbackMaterialRef`, `sceneRef`: valid during the call; never deleted here.
    bool importObj(const java::String& path, const Vector3Dd& translation,
        double uniformScale, const SimpleMaterial* fallbackMaterialRef, SimpleScene* sceneRef) const;
public:
    ReaderMitScene();
    virtual ~ReaderMitScene() {}

    /// BORROW: `fileNameRef`, `outSceneRef`: valid during the call; never deleted here.
    void importEnvironment(const char* fileNameRef, SimpleScene* outSceneRef);
};

#endif
