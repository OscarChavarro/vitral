#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include <math.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const double TOLERANCE = 1e-9;

static String
diagnosticsText(const ArrayList<WrlDiagnostic> &diagnostics)
{
    String text;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        text += diagnostics.get(i).toString().c_str();
        text += "\n";
    }
    return text;
}

/// Reads etc/geometry/vrml/<name> into the scene; the diagnostics of the import
static ArrayList<WrlDiagnostic>
importScene(const char *name, SimpleScene *scene)
{
    String url = String(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/") + name;
    FilePersistenceElement *source = FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    ArrayList<WrlDiagnostic> diagnostics;
    EXPECT_NE(source, NULL);
    if ( source == NULL ) {
        return diagnostics;
    }
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    EXPECT_NE(document, NULL);
    if ( document != NULL ) {
        WrlSceneImporter::importScene(*document, url.c_str(), NULL, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

/// Reads a VRML text into the scene, as if from etc/geometry/vrml; the diagnostics of the import
static ArrayList<WrlDiagnostic>
importText(const String &text, SimpleScene *scene)
{
    String url = String(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/inline.wrl");
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        ((const unsigned char *)(text.c_str())), text.length());
    ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    EXPECT_NE(document, NULL);
    if ( document != NULL ) {
        WrlSceneImporter::importScene(*document, url.c_str(), NULL, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

static void
expectNear(const Vector3Dd &a, const Vector3Dd &b, double tolerance = TOLERANCE)
{
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

static void
expectColor(const ColorRgb &color, double r, double g, double b)
{
    EXPECT_NEAR(color.r(), r, TOLERANCE);
    EXPECT_NEAR(color.g(), g, TOLERANCE);
    EXPECT_NEAR(color.b(), b, TOLERANCE);
}

/// A VRML point (Y up) in VITRAL coordinates (Z up)
static Vector3Dd
zUp(double x, double y, double z)
{
    return Vector3Dd(x, -z, y);
}

/// Where the body places a point of its geometry
static Vector3Dd
placed(const SimpleBody *body, const Vector3Dd &local)
{
    return body->getAffinePlacement().multiply(local);
}


TEST(WrlSceneImporterTest, ImportsPrimitivesAsPrimitives)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("primitives.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 5);

    Box *box = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(Box::CLASS) ? (Box *)(bodies.get(0)->getGeometry()) : (Box *)NULL);
    ASSERT_NE(box, NULL);
    expectNear(placed(bodies.get(0), Vector3Dd(1, 0.5, 1.5)), zUp(-3.5, 0.5, 1.5));
    expectColor(bodies.get(0)->getMaterial()->getDiffuse(), 0.8, 0.2, 0.2);

    Sphere *sphere = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(Sphere::CLASS) ? (Sphere *)(bodies.get(1)->getGeometry()) : (Sphere *)NULL);
    ASSERT_NE(sphere, NULL);
    EXPECT_EQ(sphere->getRadius(), 1.25);
    expectNear(placed(bodies.get(1), Vector3Dd(0, 0, 0)), zUp(-1.5, 0, 0));
    EXPECT_NEAR(bodies.get(1)->getMaterial()->getPhongExponent(), 64.0, TOLERANCE);
    expectColor(bodies.get(1)->getMaterial()->getSpecular(), 1, 1, 1);

    // VITRAL's Cone stands on z = 0: its base centre and apex land where VRML puts them
    Cone *cone = ((bodies.get(2)->getGeometry()) != NULL && (bodies.get(2)->getGeometry())->instanceOf(Cone::CLASS) ? (Cone *)(bodies.get(2)->getGeometry()) : (Cone *)NULL);
    ASSERT_NE(cone, NULL);
    EXPECT_EQ(cone->getBottomRadius(), 1.0);
    EXPECT_EQ(cone->getTopRadius(), 0.0);
    EXPECT_EQ(cone->getHeight(), 3.0);
    expectNear(placed(bodies.get(2), Vector3Dd(0, 0, 0)), zUp(1.5, -1.5, 0));
    expectNear(placed(bodies.get(2), Vector3Dd(0, 0, 3)), zUp(1.5, 1.5, 0));
    EXPECT_NEAR(bodies.get(2)->getMaterial()->getOpacity(), 0.75, TOLERANCE);

    Cone *cylinder = ((bodies.get(3)->getGeometry()) != NULL && (bodies.get(3)->getGeometry())->instanceOf(Cone::CLASS) ? (Cone *)(bodies.get(3)->getGeometry()) : (Cone *)NULL);
    ASSERT_NE(cylinder, NULL);
    EXPECT_EQ(cylinder->getTopRadius(), 0.75);
    expectNear(placed(bodies.get(3), Vector3Dd(0, 0, 2.5)), zUp(4.5, 1.25, 0));
    expectColor(bodies.get(3)->getMaterial()->getAmbient(), 0.4, 0.4, 0.1);
    expectColor(bodies.get(3)->getMaterial()->getEmission(), 0.1, 0.1, 0);

    // No Appearance: unlit white
    expectColor(bodies.get(4)->getMaterial()->getEmission(), 1, 1, 1);
    expectColor(bodies.get(4)->getMaterial()->getDiffuse(), 0, 0, 0);

    ASSERT_EQ(scene.getCameras().size(), 1);
    expectNear(scene.getActiveCamera()->getPosition(), zUp(0, 1, 12));
    expectNear(scene.getActiveCamera()->getFront(), Vector3Dd(0, 1, 0));
}

TEST(WrlSceneImporterTest, ComposesTransformsAndSharesGeometry)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("transforms.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 4);
    EXPECT_EQ(bodies.get(0)->getGeometry(), bodies.get(1)->getGeometry());
    EXPECT_EQ(bodies.get(0)->getGeometry(), bodies.get(2)->getGeometry());
    EXPECT_TRUE(bodies.get(0)->getName().equals("ball"));

    expectNear(placed(bodies.get(0), Vector3Dd(0, 0, 0)), zUp(-5, 0, 0));
    // 90 degrees about +Z around (1, 0, 0) takes the origin to (1, -1, 0)
    expectNear(placed(bodies.get(1), Vector3Dd(0, 0, 0)), zUp(1, -1, 0));
    // The scaled sphere keeps its orientation (no reflection)
    EXPECT_GT(bodies.get(2)->getAffinePlacement().determinant(), 0.0);
    // Four nested levels: centre (0, 5, 0), half the size
    expectNear(placed(bodies.get(3), Vector3Dd(0, 0, 0)), zUp(0, 5, 0));
    Vector3Dd edge = placed(bodies.get(3), Vector3Dd(1, 0, 0)).subtract(placed(bodies.get(3), Vector3Dd(0, 0, 0)));
    EXPECT_NEAR(edge.length(), 0.5, TOLERANCE);
}

/// The quarter colors of earthPixel.wrl, sampled where VRML puts them (6.43: u = 0 at -Z, counterclockwise from +Y)
TEST(WrlSceneImporterTest, SphereTextureFollowsTheVrmlConvention)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("earthPixel.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    SimpleBody *body = scene.getSimpleBodies().get(0);
    Image *texture = body->getTexture();
    ASSERT_NE(texture, NULL);
    ASSERT_EQ(texture->getXSize(), 8);
    ASSERT_EQ(texture->getYSize(), 4);

    const double s = sqrt(0.5);
    // VRML direction, expected u, and the red, green and blue of its quarter
    const double samples[4][6] = {
        { -s, 0, -s, 0.125, 0xC0, 0x00 },
        { -s, 0, s, 0.375, 0x00, 0xC0 },
        { s, 0, s, 0.625, 0x00, 0x00 },
        { s, 0, -s, 0.875, 0xC0, 0xC0 }
    };
    for ( int i = 0; i < 4; i++ ) {
        Vector3Dd direction = zUp(samples[i][0], samples[i][1], samples[i][2]);
        RayHit hit(RayHit::DETAIL_UV, FALSE);
        ASSERT_TRUE(body->doIntersectionFirstHit(Ray::fromAffine(direction.multiply(20.0), direction.multiply(-1.0)), &hit));
        double u = hit.getU() - floor(hit.getU());
        EXPECT_NEAR(u, samples[i][3], 1e-6);
        EXPECT_NEAR(hit.getV(), 0.5, 1e-6);
        // The row the shaders sample: row 0 at v = 1
        RGBPixel *pixel = texture->getPixelRgb(((int)(u * 8.0)), ((int)((1.0 - hit.getV()) * 4.0)));
        EXPECT_EQ(((unsigned char)(pixel->getR())), samples[i][4]);
        EXPECT_EQ(((unsigned char)(pixel->getG())), samples[i][5]);
        delete pixel;
    }
    // The lighter top row is up (+Y in VRML)
    Vector3Dd up = zUp(0.1, 1, 0).normalized();
    RayHit hit(RayHit::DETAIL_UV, FALSE);
    ASSERT_TRUE(body->doIntersectionFirstHit(Ray::fromAffine(up.multiply(20.0), up.multiply(-1.0)), &hit));
    EXPECT_GT(hit.getV(), 0.75);
    RGBPixel *pixel = texture->getPixelRgb(0, ((int)((1.0 - hit.getV()) * 4.0)));
    EXPECT_EQ(((unsigned char)(pixel->getR())), 0xFF);
    delete pixel;
}

TEST(WrlSceneImporterTest, ImportsLightsCamerasAndReportsLosses)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("lightsAndBackground.wrl", &scene);
    const ArrayList<Light *> &lights = scene.getLights();
    ASSERT_EQ(lights.size(), 3);
    PointLight *point = ((lights.get(0)) != NULL && (lights.get(0))->instanceOf(PointLight::CLASS) ? (PointLight *)(lights.get(0)) : (PointLight *)NULL);
    ASSERT_NE(point, NULL);
    expectNear(point->getPosition(), zUp(0, 5, 0));
    expectColor(point->getEmission(), 0.8, 0.72, 0.64);
    SpotLight *spot = ((lights.get(1)) != NULL && (lights.get(1))->instanceOf(SpotLight::CLASS) ? (SpotLight *)(lights.get(1)) : (SpotLight *)NULL);
    ASSERT_NE(spot, NULL);
    EXPECT_NEAR(spot->getRadius(), cos(0.5), TOLERANCE);
    EXPECT_NEAR(spot->getFalloff(), cos(0.7), TOLERANCE);
    expectNear(spot->getPointsAt().subtract(spot->getPosition()), zUp(-0.5, -1, -0.5));
    ASSERT_NE(((lights.get(2)) != NULL && (lights.get(2))->instanceOf(DirectionalLight::CLASS) ? (DirectionalLight *)(lights.get(2)) : (DirectionalLight *)NULL), NULL);

    ASSERT_EQ(scene.getCameras().size(), 2);
    EXPECT_EQ(scene.getActiveCamera(), scene.getCameras().get(0));
    EXPECT_TRUE(scene.getCameras().get(1)->getName().equals("Side"));
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_NE((scene.getActiveBackground() != NULL && scene.getActiveBackground()->instanceOf(SimpleBackground::CLASS) ? (SimpleBackground *)scene.getActiveBackground() : (SimpleBackground *)NULL), NULL);

    // Panorama URLs, Fog, the PointLight attenuation, the DirectionalLight ambientIntensity and scope
    const int lines[] = { 15, 36, 38, 50, 50 };
    ASSERT_EQ(diagnostics.size(), 5);
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_FALSE(diagnostics.get(i).isError());
        EXPECT_EQ(diagnostics.get(i).getLine(), lines[i]);
    }
}

TEST(WrlSceneImporterTest, BehaviourHasNoEffectOnTheScene)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("behaviourKept.wrl", &scene);
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_EQ(scene.getLights().size(), 0);
    // Sound and MovieTexture
    EXPECT_EQ(diagnostics.size(), 2);
}

TEST(WrlSceneImporterTest, ImportsEveryCombinationOfCapsAsTheParts)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("capsCombinations.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 12);

    // Cylinders: side, top and bottom in binary order, TRUE first; then Cones: side and bottom
    for ( int i = 0; i < 12; i++ ) {
        Cone *cone = ((bodies.get(i)->getGeometry()) != NULL && (bodies.get(i)->getGeometry())->instanceOf(Cone::CLASS) ? (Cone *)(bodies.get(i)->getGeometry()) : (Cone *)NULL);
        ASSERT_NE(cone, NULL);
        BOOLEAN cylinder = i < 8;
        int k = cylinder ? i : i - 8;
        BOOLEAN side = cylinder ? k < 4 : k < 2;
        BOOLEAN top = cylinder && k % 4 < 2;
        BOOLEAN bottom = k % 2 == 0;
        EXPECT_EQ(cone->hasSide(), side);
        EXPECT_EQ(cone->hasTop(), top);
        EXPECT_EQ(cone->hasBottom(), bottom);
        EXPECT_EQ(cone->isClosed(), cylinder ? i == 0 : k == 0);
        // VRML's top, at y = h/2, is VITRAL's z = height
        Vector3Dd translation = cylinder ? zUp(2 * k, 3, 0) : zUp(2 * k, 0, 0);
        expectNear(placed(bodies.get(i), Vector3Dd(0, 0, cone->getHeight())), translation.add(zUp(0, 0.75, 0)));
    }
}

TEST(WrlSceneImporterTest, ImportsFaceSetsWithoutSplittingTheirFaces)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("indexedFaceSets.wrl", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 8);

    // triangles: the last face has no -1
    TriangleMesh *triangles = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)(bodies.get(0)->getGeometry()) : (TriangleMesh *)NULL);
    ASSERT_NE(triangles, NULL);
    EXPECT_EQ(triangles->getNumVertices(), 4);
    EXPECT_EQ(triangles->getNumTriangles(), 2);
    EXPECT_EQ(triangles->getVertexNormals().size(), 0);

    // quads: a cube with a color per vertex
    QuadMesh *quads = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(1)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(quads, NULL);
    EXPECT_EQ(quads->getNumVertices(), 8);
    EXPECT_EQ(quads->getNumQuads(), 6);
    ASSERT_EQ(quads->getVertexColors().size(), 24);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5), 1.0);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5 + 1), 0.0);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5 + 2), 1.0);

    // mixed and concave: polygons kept
    PolygonMesh *mixed = ((bodies.get(2)->getGeometry()) != NULL && (bodies.get(2)->getGeometry())->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)(bodies.get(2)->getGeometry()) : (PolygonMesh *)NULL);
    ASSERT_NE(mixed, NULL);
    EXPECT_EQ(mixed->getVertexCount(), 12);
    ASSERT_EQ(mixed->getFaceCount(), 3);
    EXPECT_EQ(mixed->getFace(0).size(), 5);
    EXPECT_EQ(mixed->getFace(1).size(), 4);
    EXPECT_EQ(mixed->getFace(2).size(), 3);
    EXPECT_TRUE(mixed->isConvex());
    EXPECT_FALSE(mixed->isSolid());
    PolygonMesh *concave = ((bodies.get(3)->getGeometry()) != NULL && (bodies.get(3)->getGeometry())->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)(bodies.get(3)->getGeometry()) : (PolygonMesh *)NULL);
    ASSERT_NE(concave, NULL);
    EXPECT_EQ(concave->getVertexCount(), 6);
    EXPECT_EQ(concave->getFace(0).size(), 6);
    EXPECT_FALSE(concave->isConvex());

    // faceColors: points 1 and 2 are on faces of different colors, so they are split
    QuadMesh *faceColors = ((bodies.get(4)->getGeometry()) != NULL && (bodies.get(4)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(4)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(faceColors, NULL);
    EXPECT_EQ(faceColors->getNumVertices(), 8);
    EXPECT_EQ(faceColors->getNumQuads(), 2);
    // First face blue (colorIndex 1), second red
    EXPECT_EQ(faceColors->getVertexColors().get(2), 1.0);
    EXPECT_EQ(faceColors->getVertexColors().get(3 * 4), 1.0);
    EXPECT_EQ(faceColors->getQuadIndices().get(4), 6);
    EXPECT_EQ(faceColors->getQuadIndices().get(7), 7);

    // explicitNormals: normals kept; ccw FALSE reverses the faces
    QuadMesh *bent = ((bodies.get(5)->getGeometry()) != NULL && (bodies.get(5)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(5)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(bent, NULL);
    ASSERT_EQ(bent->getVertexNormals().size(), 12);
    EXPECT_EQ(bent->getVertexNormals().get(0), -0.3);
    QuadMesh *clockwise = ((bodies.get(6)->getGeometry()) != NULL && (bodies.get(6)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(6)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(clockwise, NULL);
    EXPECT_EQ(clockwise->getQuadIndices().get(0), 3);
    EXPECT_EQ(clockwise->getQuadIndices().get(3), 0);

    // texturedQuad: texture coordinates through texCoordIndex
    QuadMesh *textured = ((bodies.get(7)->getGeometry()) != NULL && (bodies.get(7)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(7)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(textured, NULL);
    ASSERT_EQ(textured->getVertexUvs().size(), 8);
    EXPECT_EQ(textured->getVertexUvs().get(4), 1.0);
    EXPECT_EQ(textured->getVertexUvs().get(5), 1.0);

    // Only the crease angle without normals is a loss of the face sets
    String text = diagnosticsText(diagnostics);
    EXPECT_NE(text.indexOf("creaseAngle is not applied"), -1);
    EXPECT_EQ(text.indexOf("faces with fewer than 3"), -1);
    EXPECT_EQ(text.indexOf("IndexedFaceSet is not imported"), -1);
}

TEST(WrlSceneImporterTest, ImportsElevationGridsAsSurfaces)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("elevationGrid.wrl", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 2);

    ElevationGridSurface *first = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(ElevationGridSurface::CLASS) ? (ElevationGridSurface *)(bodies.get(0)->getGeometry()) : (ElevationGridSurface *)NULL);
    ASSERT_NE(first, NULL);
    EXPECT_EQ(first->getXDimension(), 5);
    EXPECT_EQ(first->getZDimension(), 4);
    EXPECT_EQ(first->getZSpacing(), 1.25);
    EXPECT_EQ(first->getHeight(2, 1), 1.5);
    EXPECT_EQ(first->getColors().size(), 20);
    EXPECT_TRUE(first->isColorPerVertex());
    EXPECT_FALSE(first->isSolid());
    EXPECT_EQ(first->getPolygonCount(), 2 * 4 * 3);
    // Point (2, 1) of the grid, in VITRAL's Z up
    expectNear(placed(bodies.get(0), Vector3Dd(2, 1.5, 1.25)), zUp(2, 1.5, 1.25));

    ElevationGridSurface *second = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(ElevationGridSurface::CLASS) ? (ElevationGridSurface *)(bodies.get(1)->getGeometry()) : (ElevationGridSurface *)NULL);
    ASSERT_NE(second, NULL);
    EXPECT_FALSE(second->isColorPerVertex());
    EXPECT_EQ(second->getColors().size(), 4);

    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_NE(diagnostics.get(0).getMessage().indexOf("creaseAngle"), -1);
}

TEST(WrlSceneImporterTest, ImportsExtrusionsAsSurfaces)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("extrusion.wrl", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 4);
    for ( int i = 0; i < 4; i++ ) {
        ASSERT_NE(((bodies.get(i)->getGeometry()) != NULL && (bodies.get(i)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(i)->getGeometry()) : (ExtrusionSurface *)NULL), NULL);
    }
    ExtrusionSurface *defaults = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(0)->getGeometry()) : (ExtrusionSurface *)NULL);
    EXPECT_EQ(defaults->getCrossSection().size(), 5);
    EXPECT_EQ(defaults->getSpine().size(), 2);
    EXPECT_TRUE(defaults->hasBeginCap());
    ExtrusionSurface *vase = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(1)->getGeometry()) : (ExtrusionSurface *)NULL);
    EXPECT_EQ(vase->getScales().size(), 5);
    EXPECT_FALSE(vase->hasEndCap());
    ExtrusionSurface *twisted = ((bodies.get(3)->getGeometry()) != NULL && (bodies.get(3)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(3)->getGeometry()) : (ExtrusionSurface *)NULL);
    ASSERT_EQ(twisted->getOrientationAngles().size(), 4);
    EXPECT_EQ(twisted->getOrientationAngles().get(3), 1.5);

    // The ring is closed: its boundary representation is a solid
    ExtrusionSurface *ring = ((bodies.get(2)->getGeometry()) != NULL && (bodies.get(2)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(2)->getGeometry()) : (ExtrusionSurface *)NULL);
    PolyhedralBoundedSolid *solid = ring->exportToPolyhedralBoundedSolid();
    EXPECT_NE(solid, NULL);
    delete solid;

    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_NE(diagnostics.get(0).getMessage().indexOf("creaseAngle"), -1);
}

TEST(WrlSceneImporterTest, ImportsLinesAndPointsWithAPickRadius)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importScene("linesAndPoints.wrl", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 3);
    EXPECT_EQ(diagnostics.size(), 0);

    PolylineSet *first = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)(bodies.get(0)->getGeometry()) : (PolylineSet *)NULL);
    ASSERT_NE(first, NULL);
    ASSERT_EQ(first->getPolylines().size(), 2);
    EXPECT_EQ(first->getPolylines().get(1).size(), 5);
    EXPECT_TRUE(first->isColorPerVertex());
    ASSERT_EQ(first->getColors().size(), 8);
    EXPECT_EQ(first->getColors().get(4).r(), 0.0);
    EXPECT_EQ(first->getColors().get(4).b(), 1.0);
    // A two hundredth of the diagonal of the points' box, 3 x 3
    EXPECT_NEAR(first->getPickRadius(), sqrt(18.0) / 200.0, 1e-12);
    EXPECT_EQ(first->getSegmentCount(), 3 + 4);

    PolylineSet *second = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)(bodies.get(1)->getGeometry()) : (PolylineSet *)NULL);
    ASSERT_NE(second, NULL);
    EXPECT_FALSE(second->isColorPerVertex());
    ASSERT_EQ(second->getColors().size(), 2);
    EXPECT_EQ(second->getColors().get(1).b(), 1.0);

    PointCloud *cloud = ((bodies.get(2)->getGeometry()) != NULL && (bodies.get(2)->getGeometry())->instanceOf(PointCloud::CLASS) ? (PointCloud *)(bodies.get(2)->getGeometry()) : (PointCloud *)NULL);
    ASSERT_NE(cloud, NULL);
    EXPECT_EQ(cloud->getPoints().size(), 8);
    EXPECT_EQ(cloud->getColors().size(), 8);
    expectNear(placed(bodies.get(2), Vector3Dd(1, 1, 1)), zUp(4, 0, 1));

    // Lines and points without a Material are unlit white
    EXPECT_EQ(bodies.get(0)->getMaterial()->getEmission().r(), 1.0);
    EXPECT_EQ(bodies.get(0)->getMaterial()->getDiffuse().r(), 0.0);
}

TEST(WrlSceneImporterTest, LineColorsSplitPointsAndMaterialsAreEmissiveOnly)
{
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Shape {\n"
        "  appearance Appearance { material Material { diffuseColor 1 0 0 emissiveColor 0 0.5 0 } }\n"
        "  geometry IndexedLineSet {\n"
        "    coord Coordinate { point [ 0 0 0, 1 0 0, 2 0 0 ] }\n"
        "    coordIndex [ 0 1 -1, 1 2 -1, 0 -1, 2 7 -1 ]\n"
        "    color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n"
        "    colorIndex [ 0 1 -1, 2 0 -1 ]\n"
        "  }\n"
        "}\n", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 1);
    PolylineSet *lines = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)(bodies.get(0)->getGeometry()) : (PolylineSet *)NULL);
    ASSERT_NE(lines, NULL);
    // Point 1 is green in the first polyline and blue in the second: it is split
    ASSERT_EQ(lines->getPoints().size(), 4);
    EXPECT_EQ(lines->getPolylines().get(1).get(0), 3);
    EXPECT_EQ(lines->getColors().get(1).g(), 1.0);
    EXPECT_EQ(lines->getColors().get(3).b(), 1.0);
    EXPECT_EQ(lines->getColors().get(2).r(), 1.0);
    EXPECT_EQ(bodies.get(0)->getMaterial()->getDiffuse().r(), 0.0);
    EXPECT_EQ(bodies.get(0)->getMaterial()->getEmission().g(), 0.5);
    // The single point and the index out of range
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_NE(diagnostics.get(0).getMessage().indexOf("are dropped: 2"), -1);
}

TEST(WrlSceneImporterTest, ImportsNonUniformScales)
{
    // As in NIST's TextureTransform tests: the inverse of this placement used to
    // end in a last row off [0 0 0 1] by a rounding, and the Shape was left out
    SimpleScene scene;
    ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Transform {\n"
        "  scale 0.615111 0.615111 0.615112\n"
        "  translation -8 -3 2\n"
        "  children Shape { geometry Box { } }\n"
        "}\n", &scene);
    const ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 1);
    EXPECT_EQ(diagnostics.size(), 0);
    expectNear(placed(bodies.get(0), Vector3Dd(1, 1, 1)), zUp(-8 + 0.615111, -3 + 0.615111, 2 + 0.615112));
}

VITRAL_TEST_MAIN()
