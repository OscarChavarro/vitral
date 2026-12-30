#ifndef __WRL_SCENE_IMPORTER__
#define __WRL_SCENE_IMPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/background/Background.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

/**
Import of a VRML 97 document into a `SimpleScene`, keeping the primitives
as VITRAL primitives: a `Sphere` node gives a `Sphere`, never a mesh. The
document is expanded first (`WrlPrototypeExpander`).

- Axes: VRML is Y up and VITRAL Z up; the whole scene is turned +90
  degrees about X.
- Grouping nodes give the placement of their children, which goes to each
  body as its affine placement. A geometry node used by several shapes
  gives one geometry, owned by the first body.
- Materials and lights map as the plan of the package says (6.4, 6.5);
  each Viewpoint gives a camera, the first one active, and the first
  Background the background: a `CubeMapBackground` when its six panorama
  images can be had, else a `SimpleBackground`.
- `Inline` files, `ImageTexture` images and the panorama come from the
  `WrlResourceProvider`, by URLs resolved against the file that names
  them. An Inline document is read, expanded and imported in place, with
  its URLs resolved against its own URL; one that includes itself is
  reported and left out.
- Behaviour (sensors, interpolators, scripts, sound) has no effect.

What can not be represented, or only approximately, is reported as a
warning on the line of its node.
*/
class WrlSceneImporter {
  private:
    static const int MAXIMUM_INLINE_DEPTH = 32;

    /// BORROW: scene of the caller, which owns what is imported; must outlive this importer; never
    /// deleted here.
    SimpleScene *sceneRef;
    /// BORROW: list of the caller, where the problems are added; may be null; never deleted here.
    java::ArrayList<WrlDiagnostic> *diagnosticsRef;
    /// BORROW: provider of the caller, or null; must outlive this importer; never deleted here.
    WrlResourceProvider *providerRef;
    /// The URL of the document whose nodes are being imported
    java::String baseUrl;
    /// The URLs of the documents being imported: the given one, then the Inline documents inside it
    java::ArrayList<java::String> inlineUrls;
    /// The expanded Inline documents, kept until the end: their nodes are keys of `geometries` and `images`
    /// OWN: elements deleted in `WrlSceneImporter::~WrlSceneImporter`.
    java::ArrayList<WrlDocument *> inlineDocuments;
    /// The line of the outermost Inline being imported, where what happens inside it is reported
    int inlineLine;
    /// BORROW: elements owned by the scene (`SimpleScene::addGeometry`); null for a geometry not
    /// imported.
    java::HashMap<const WrlNode *, Geometry *> geometries;
    /// BORROW: elements owned by the scene; null for an image that is not imported.
    java::HashMap<const WrlNode *, Image *> images;
    bool backgroundFound;

    /// BORROW: `inSceneRef`: scene of the caller, which owns what is imported; must outlive this
    /// importer; never deleted here.
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    /// BORROW: `inProviderRef`: provider of the caller, or null; must outlive this importer; never
    /// deleted here.
    WrlSceneImporter(
        SimpleScene *inSceneRef, java::ArrayList<WrlDiagnostic> *inDiagnosticsRef, WrlResourceProvider *inProviderRef,
        const java::String &inBaseUrl);
    ~WrlSceneImporter();

    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void report(const WrlNode *nodeRef, const java::String &message);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void importNode(const WrlNode *nodeRef, const Matrix4x4d &placement, bool topLevel);
    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    void importChildren(const WrlNode *nodeRef, const char *fieldRef, const Matrix4x4d &placement);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void importInline(const WrlNode *nodeRef, const Matrix4x4d &placement);
    bool isBeingInlined(const java::String &url) const;
    /// BORROW: `shapeRef`: valid during the call; never deleted here.
    void importShape(const WrlNode *shapeRef, const Matrix4x4d &placement);
    /// ARENA: `nodeRef`: node of the expanded document; also a key of the geometry map during the
    /// import.
    /// BORROW: `localRef`: valid during the call; never deleted here.
    /// BORROW (return): geometry of the scene, the same for every call with a node; may be null;
    /// never deleted by the caller.
    Geometry *importGeometry(const WrlNode *nodeRef, Matrix4x4d *localRef);

    /**
    The inverse of an affine matrix, also affine: `Matrix4x4d::inverse` may
    leave the last row a rounding off [0 0 0 1] (as with a non-uniform
    scale), which an affine placement does not accept
    */
    static Matrix4x4d affineInverse(const Matrix4x4d &forward);
    /// BORROW: `shapeRef`: valid during the call; never deleted here.
    SimpleMaterial importMaterial(const WrlNode *shapeRef, bool textured, bool unlit);
    /// BORROW: `shapeRef`: valid during the call; never deleted here.
    /// BORROW (return): image owned by the scene, or null; never deleted by the caller.
    Image *importTexture(const WrlNode *shapeRef);
    /// OWN (return): new image, or null when none can be read; the caller deletes it.
    Image *readImage(const WrlFieldValue &urls);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    /// OWN (return): new background, or null; the caller gives it to the scene; its images belong
    /// to the scene.
    Background *importPanorama(const WrlNode *nodeRef);
    /// The image with an alpha channel: itself, or an opaque copy that replaces it (deleted)
    /// OWN: `image`: ownership passes to this function, which returns it or deletes it after the
    /// copy.
    /// OWN (return): the image given or its new copy; the caller owns it.
    static RGBAImageUncompressed *withAlpha(Image *image);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void importLight(const WrlNode *nodeRef, const Matrix4x4d &placement, bool topLevel);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void importViewpoint(const WrlNode *nodeRef, const Matrix4x4d &placement);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    void importBackground(const WrlNode *nodeRef);

    /// BORROW: `transformRef`: valid during the call; never deleted here.
    static Matrix4x4d transformOf(const WrlNode *transformRef);
    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    static Vector3Dd vectorOf(const WrlNode *nodeRef, const char *fieldRef);
    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    static ColorRgb colorOf(const WrlNode *nodeRef, const char *fieldRef, double factor);
    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    static double numberOf(const WrlNode *nodeRef, const char *fieldRef);
    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`; may be null.
    static const WrlNode *nodeOf(const WrlNode *nodeRef, const char *fieldRef);

  public:
    WrlSceneImporter(const WrlSceneImporter &) = delete;
    WrlSceneImporter &operator=(const WrlSceneImporter &) = delete;

    /**
    Adds the bodies, lights, cameras, background and images of the
    document to the scene, which owns them.
    @param baseUrl the URL of the document, for the URLs it names
    @param providerRef gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnosticsRef where losses and problems are added; may be nullptr
    */
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import; never
    /// deleted here.
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    static void importScene(
        const WrlDocument &document,
        const java::String &baseUrl,
        WrlResourceProvider *providerRef,
        SimpleScene *sceneRef,
        java::ArrayList<WrlDiagnostic> *diagnosticsRef);

    /// From VRML coordinates (Y up) to VITRAL ones (Z up): +90 degrees about X
    static Matrix4x4d getYUpToZUp();
};

#endif
