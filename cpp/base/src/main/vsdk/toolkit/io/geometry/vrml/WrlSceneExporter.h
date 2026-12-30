#ifndef __WRL_SCENE_EXPORTER__
#define __WRL_SCENE_EXPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeExporter.h"

class Background;
class Camera;
class Geometry;
class Image;
class Light;
class SimpleBody;
class SimpleMaterial;

/**
`SimpleScene` to `WrlDocument`, the inverse of `WrlSceneImporter`
(VRML 97 clause 6; plan section 7):

- a `WorldInfo` and a `NavigationInfo` when the configuration has them;
- the active background as a `Background`;
- the cameras as `Viewpoint`s, the active one first (it is the bound one);
- the lights as `PointLight`, `SpotLight` and `DirectionalLight`;
- one `Transform` per body, with a `Shape` of its geometry
  (`_WrlGeometryNodeExporter`), its material and its texture. A geometry,
  material or texture of several bodies is written once and then used
  again (`USE`).

The placement of a body becomes the fields of its Transform
(`WrlTransformDecomposition`). A placement with a reflection cannot be
written that way: the geometry is written already placed.

What the document cannot keep is reported as warnings, without a line.
*/
class WrlSceneExporter {
  private:
    static const double PROPORTION_TOLERANCE;
    /// BORROW: string constant; never deleted.
    static const char *const KEYWORDS[];

    /// BORROW: configuration of the caller; must outlive this object; never deleted here.
    const WrlExportConfiguration &configuration;
    /// BORROW: list of the caller, where the problems are added; may be null; never deleted here.
    java::ArrayList<WrlDiagnostic> *diagnosticsRef;
    /// OWN: elements handed by `exportScene` to the new `WrlDocument`, which deletes them.
    java::ArrayList<WrlNode *> nodes;
    java::ArrayList<WrlStatement> statements;
    _WrlGeometryNodeExporter geometryExporter;
    /// ARENA: node of the `nodes` list; deleted with the exported document; may be null.
    java::HashMap<const Geometry *, const WrlNode *> geometryNodes;
    /// BORROW: geometries of the scene of the caller; only compared; never deleted here.
    java::HashMap<const Geometry *, Matrix4x4d> geometryLocals;
    /// ARENA: node of the `nodes` list; deleted with the exported document; may be null.
    java::HashMap<const SimpleMaterial *, const WrlNode *> materialNodes;
    /// ARENA: node of the `nodes` list; deleted with the exported document.
    java::HashMap<const Image *, const WrlNode *> textureNodes;

    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    WrlSceneExporter(const WrlExportConfiguration &inConfiguration, java::ArrayList<WrlDiagnostic> *inDiagnosticsRef);

    void report(const java::String &message);
    /// ARENA: `nodeRef`: node of the `nodes` list; deleted with the exported document; may be null.
    void addRoot(const WrlNode *nodeRef);
    Matrix4x4d getToFile() const;

    void exportWorldInfo();
    void exportNavigationInfo();
    /// BORROW: `backgroundRef`: valid during the call; never deleted here.
    void exportBackground(Background *backgroundRef);
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    void exportViewpoint(const Camera *cameraRef);
    /// BORROW: `lightRef`: valid during the call; never deleted here.
    void exportLight(const Light *lightRef);
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    void exportBody(SimpleBody *bodyRef);
    /// BORROW: `bodyRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; may be null.
    const WrlNode *appearanceOf(SimpleBody *bodyRef, bool linesOrPoints);
    /// BORROW: `materialRef`: material of a body of the scene, or null; also a key of
    /// `materialNodes` during the export.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document; null for no
    /// Material.
    const WrlNode *materialOf(const SimpleMaterial *materialRef, bool linesOrPoints);
    /// BORROW: `imageRef`: texture of a body of the scene; also a key of `textureNodes` during the
    /// export.
    /// ARENA (return): node of the `nodes` list; deleted with the exported document.
    const WrlNode *textureOf(Image *imageRef);

    /// BORROW: `colorRef`, `intensityRef`: valid during the call; never deleted here.
    static void splitEmission(const ColorRgb &emission, ColorRgb *colorRef, double *intensityRef);
    static bool isIdCharacter(char c);

  public:
    WrlSceneExporter(const WrlSceneExporter &) = delete;
    WrlSceneExporter &operator=(const WrlSceneExporter &) = delete;

    /**
    @param diagnosticsRef where losses are added; may be nullptr
    @return a new document, owned by the caller
    */
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static WrlDocument *exportScene(
        const SimpleScene &scene,
        const WrlExportConfiguration &configuration,
        java::ArrayList<WrlDiagnostic> *diagnosticsRef);

    /// From VITRAL coordinates (Z up) to VRML ones (Y up): -90 degrees about X, exactly
    static Matrix4x4d getZUpToYUp();

    /**
    A name as a VRML identifier (Annex A.3): characters that cannot be in
    one become '_', a leading digit, '+' or '-' gets a '_' before it, and
    a keyword one after it.
    */
    static java::String identifierOf(const java::String &name);
};

#endif
