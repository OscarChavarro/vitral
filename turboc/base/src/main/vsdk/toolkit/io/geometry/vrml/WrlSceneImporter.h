#ifndef __WRL_SCENE_IMPORTER__
#define __WRL_SCENE_IMPORTER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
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
  Background the background: a `CubemapBackground` when its six panorama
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
    enum { MAXIMUM_INLINE_DEPTH = 32 };

    SimpleScene *scene;
    ArrayList<WrlDiagnostic> *diagnostics;
    WrlResourceProvider *provider;
    /// The URL of the document whose nodes are being imported
    String baseUrl;
    /// The URLs of the documents being imported: the given one, then the Inline documents inside it
    ArrayList<String> inlineUrls;
    /// The expanded Inline documents, kept until the end: their nodes are keys of `geometries` and `images`
    ArrayList<WrlDocument *> inlineDocuments;
    /// The line of the outermost Inline being imported, where what happens inside it is reported
    int inlineLine;
    HashMap<const WrlNode *, Geometry *> geometries;
    HashMap<const WrlNode *, Image *> images;
    BOOLEAN backgroundFound;

    WrlSceneImporter(
        SimpleScene *inScene, ArrayList<WrlDiagnostic> *inDiagnostics, WrlResourceProvider *inProvider,
        const String &inBaseUrl);
    ~WrlSceneImporter();

    void report(const WrlNode *node, const String &message);
    void importNode(const WrlNode *node, const Matrix4x4d &placement, BOOLEAN topLevel);
    void importChildren(const WrlNode *node, const char *field, const Matrix4x4d &placement);
    void importInline(const WrlNode *node, const Matrix4x4d &placement);
    BOOLEAN isBeingInlined(const String &url) const;
    void importShape(const WrlNode *shape, const Matrix4x4d &placement);
    Geometry *importGeometry(const WrlNode *node, Matrix4x4d *local);

    /**
    The inverse of an affine matrix, also affine: `Matrix4x4d::inverse` may
    leave the last row a rounding off [0 0 0 1] (as with a non-uniform
    scale), which an affine placement does not accept
    */
    static Matrix4x4d affineInverse(const Matrix4x4d &forward);
    SimpleMaterial importMaterial(const WrlNode *shape, BOOLEAN textured, BOOLEAN unlit);
    Image *importTexture(const WrlNode *shape);
    Image *readImage(const WrlFieldValue &urls);
    Background *importPanorama(const WrlNode *node);
    /// The image with an alpha channel: itself, or an opaque copy that replaces it (deleted)
    static RGBAImageUncompressed *withAlpha(Image *image);
    void importLight(const WrlNode *node, const Matrix4x4d &placement, BOOLEAN topLevel);
    void importViewpoint(const WrlNode *node, const Matrix4x4d &placement);
    void importBackground(const WrlNode *node);

    static Matrix4x4d transformOf(const WrlNode *transform);
    static Vector3Dd vectorOf(const WrlNode *node, const char *field);
    static ColorRgb colorOf(const WrlNode *node, const char *field, double factor);
    static double numberOf(const WrlNode *node, const char *field);
    static const WrlNode *nodeOf(const WrlNode *node, const char *field);

  public:
  private:
    WrlSceneImporter(const WrlSceneImporter &);
    WrlSceneImporter &operator=(const WrlSceneImporter &);
  public:

    /**
    Adds the bodies, lights, cameras, background and images of the
    document to the scene, which owns them.
    @param baseUrl the URL of the document, for the URLs it names
    @param provider gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnostics where losses and problems are added; may be nullptr
    */
    static void importScene(
        const WrlDocument &document,
        const String &baseUrl,
        WrlResourceProvider *provider,
        SimpleScene *scene,
        ArrayList<WrlDiagnostic> *diagnostics);

    /// From VRML coordinates (Y up) to VITRAL ones (Z up): +90 degrees about X
    static Matrix4x4d getYUpToZUp();
};

#endif
