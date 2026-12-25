#include <cmath>
#include <string>
#include <gtest/gtest.h>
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
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

namespace {

const double TOLERANCE = 1e-9;

std::string
diagnosticsText(const java::ArrayList<WrlDiagnostic> &diagnostics)
{
    std::string text;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        text += diagnostics.get(i).toString().c_str();
        text += "\n";
    }
    return text;
}

/// Reads etc/geometry/vrml/<name> into the scene; the diagnostics of the import
java::ArrayList<WrlDiagnostic>
importScene(const char *name, SimpleScene *scene)
{
    std::string url = std::string(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/") + name;
    FilePersistenceElement *source = FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    java::ArrayList<WrlDiagnostic> diagnostics;
    EXPECT_NE(source, nullptr) << url;
    if ( source == nullptr ) {
        return diagnostics;
    }
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    EXPECT_NE(document, nullptr) << diagnosticsText(diagnostics);
    if ( document != nullptr ) {
        WrlSceneImporter::importScene(*document, url.c_str(), nullptr, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

/// Reads a VRML text into the scene, as if from etc/geometry/vrml; the diagnostics of the import
java::ArrayList<WrlDiagnostic>
importText(const std::string &text, SimpleScene *scene)
{
    std::string url = std::string(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/inline.wrl");
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    EXPECT_NE(document, nullptr) << diagnosticsText(diagnostics);
    if ( document != nullptr ) {
        WrlSceneImporter::importScene(*document, url.c_str(), nullptr, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

void
expectNear(const Vector3Dd &a, const Vector3Dd &b, double tolerance = TOLERANCE)
{
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

void
expectColor(const ColorRgb &color, double r, double g, double b)
{
    EXPECT_NEAR(color.r(), r, TOLERANCE);
    EXPECT_NEAR(color.g(), g, TOLERANCE);
    EXPECT_NEAR(color.b(), b, TOLERANCE);
}

/// A VRML point (Y up) in VITRAL coordinates (Z up)
Vector3Dd
zUp(double x, double y, double z)
{
    return Vector3Dd(x, -z, y);
}

/// Where the body places a point of its geometry
Vector3Dd
placed(const SimpleBody *body, const Vector3Dd &local)
{
    return body->getAffinePlacement().multiply(local);
}

}

TEST(WrlSceneImporterTest, ImportsPrimitivesAsPrimitives)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("primitives.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 5);

    Box *box = dynamic_cast<Box *>(bodies.get(0)->getGeometry());
    ASSERT_NE(box, nullptr);
    expectNear(placed(bodies.get(0), Vector3Dd(1, 0.5, 1.5)), zUp(-3.5, 0.5, 1.5));
    expectColor(bodies.get(0)->getMaterial()->getDiffuse(), 0.8, 0.2, 0.2);

    Sphere *sphere = dynamic_cast<Sphere *>(bodies.get(1)->getGeometry());
    ASSERT_NE(sphere, nullptr);
    EXPECT_EQ(sphere->getRadius(), 1.25);
    expectNear(placed(bodies.get(1), Vector3Dd(0, 0, 0)), zUp(-1.5, 0, 0));
    EXPECT_NEAR(bodies.get(1)->getMaterial()->getPhongExponent(), 64.0, TOLERANCE);
    expectColor(bodies.get(1)->getMaterial()->getSpecular(), 1, 1, 1);

    // VITRAL's Cone stands on z = 0: its base centre and apex land where VRML puts them
    Cone *cone = dynamic_cast<Cone *>(bodies.get(2)->getGeometry());
    ASSERT_NE(cone, nullptr);
    EXPECT_EQ(cone->getBottomRadius(), 1.0);
    EXPECT_EQ(cone->getTopRadius(), 0.0);
    EXPECT_EQ(cone->getHeight(), 3.0);
    expectNear(placed(bodies.get(2), Vector3Dd(0, 0, 0)), zUp(1.5, -1.5, 0));
    expectNear(placed(bodies.get(2), Vector3Dd(0, 0, 3)), zUp(1.5, 1.5, 0));
    EXPECT_NEAR(bodies.get(2)->getMaterial()->getOpacity(), 0.75, TOLERANCE);

    Cone *cylinder = dynamic_cast<Cone *>(bodies.get(3)->getGeometry());
    ASSERT_NE(cylinder, nullptr);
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
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("transforms.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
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
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("earthPixel.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    SimpleBody *body = scene.getSimpleBodies().get(0);
    Image *texture = body->getTexture();
    ASSERT_NE(texture, nullptr);
    ASSERT_EQ(texture->getXSize(), 8);
    ASSERT_EQ(texture->getYSize(), 4);

    const double s = std::sqrt(0.5);
    // VRML direction, expected u, and the red, green and blue of its quarter
    const double samples[4][6] = {
        { -s, 0, -s, 0.125, 0xC0, 0x00 },
        { -s, 0, s, 0.375, 0x00, 0xC0 },
        { s, 0, s, 0.625, 0x00, 0x00 },
        { s, 0, -s, 0.875, 0xC0, 0xC0 }
    };
    for ( int i = 0; i < 4; i++ ) {
        Vector3Dd direction = zUp(samples[i][0], samples[i][1], samples[i][2]);
        RayHit hit(RayHit::DETAIL_UV, false);
        ASSERT_TRUE(body->doIntersectionFirstHit(Ray::fromAffine(direction.multiply(20.0), direction.multiply(-1.0)), &hit));
        double u = hit.getU() - std::floor(hit.getU());
        EXPECT_NEAR(u, samples[i][3], 1e-6) << "sample " << i;
        EXPECT_NEAR(hit.getV(), 0.5, 1e-6);
        // The row the shaders sample: row 0 at v = 1
        RGBPixel *pixel = texture->getPixelRgb(static_cast<int>(u * 8.0), static_cast<int>((1.0 - hit.getV()) * 4.0));
        EXPECT_EQ(static_cast<unsigned char>(pixel->getR()), samples[i][4]) << "sample " << i;
        EXPECT_EQ(static_cast<unsigned char>(pixel->getG()), samples[i][5]) << "sample " << i;
        delete pixel;
    }
    // The lighter top row is up (+Y in VRML)
    Vector3Dd up = zUp(0.1, 1, 0).normalized();
    RayHit hit(RayHit::DETAIL_UV, false);
    ASSERT_TRUE(body->doIntersectionFirstHit(Ray::fromAffine(up.multiply(20.0), up.multiply(-1.0)), &hit));
    EXPECT_GT(hit.getV(), 0.75);
    RGBPixel *pixel = texture->getPixelRgb(0, static_cast<int>((1.0 - hit.getV()) * 4.0));
    EXPECT_EQ(static_cast<unsigned char>(pixel->getR()), 0xFF);
    delete pixel;
}

TEST(WrlSceneImporterTest, ImportsLightsCamerasAndReportsLosses)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("lightsAndBackground.wrl", &scene);
    const java::ArrayList<Light *> &lights = scene.getLights();
    ASSERT_EQ(lights.size(), 3);
    PointLight *point = dynamic_cast<PointLight *>(lights.get(0));
    ASSERT_NE(point, nullptr);
    expectNear(point->getPosition(), zUp(0, 5, 0));
    expectColor(point->getEmission(), 0.8, 0.72, 0.64);
    SpotLight *spot = dynamic_cast<SpotLight *>(lights.get(1));
    ASSERT_NE(spot, nullptr);
    EXPECT_NEAR(spot->getRadius(), std::cos(0.5), TOLERANCE);
    EXPECT_NEAR(spot->getFalloff(), std::cos(0.7), TOLERANCE);
    expectNear(spot->getPointsAt().subtract(spot->getPosition()), zUp(-0.5, -1, -0.5));
    ASSERT_NE(dynamic_cast<DirectionalLight *>(lights.get(2)), nullptr);

    ASSERT_EQ(scene.getCameras().size(), 2);
    EXPECT_EQ(scene.getActiveCamera(), scene.getCameras().get(0));
    EXPECT_TRUE(scene.getCameras().get(1)->getName().equals("Side"));
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_NE(dynamic_cast<SimpleBackground *>(scene.getActiveBackground()), nullptr);

    // Panorama URLs, Fog, the PointLight attenuation, the DirectionalLight ambientIntensity and scope
    const int lines[] = { 15, 36, 38, 50, 50 };
    ASSERT_EQ(diagnostics.size(), 5) << diagnosticsText(diagnostics);
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_FALSE(diagnostics.get(i).isError());
        EXPECT_EQ(diagnostics.get(i).getLine(), lines[i]) << diagnosticsText(diagnostics);
    }
}

TEST(WrlSceneImporterTest, BehaviourHasNoEffectOnTheScene)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("behaviourKept.wrl", &scene);
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_EQ(scene.getLights().size(), 0);
    // Sound and MovieTexture
    EXPECT_EQ(diagnostics.size(), 2) << diagnosticsText(diagnostics);
}

TEST(WrlSceneImporterTest, ImportsEveryCombinationOfCapsAsTheParts)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("capsCombinations.wrl", &scene);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 12);

    // Cylinders: side, top and bottom in binary order, TRUE first; then Cones: side and bottom
    for ( int i = 0; i < 12; i++ ) {
        Cone *cone = dynamic_cast<Cone *>(bodies.get(i)->getGeometry());
        ASSERT_NE(cone, nullptr) << i;
        bool cylinder = i < 8;
        int k = cylinder ? i : i - 8;
        bool side = cylinder ? k < 4 : k < 2;
        bool top = cylinder && k % 4 < 2;
        bool bottom = k % 2 == 0;
        EXPECT_EQ(cone->hasSide(), side) << i;
        EXPECT_EQ(cone->hasTop(), top) << i;
        EXPECT_EQ(cone->hasBottom(), bottom) << i;
        EXPECT_EQ(cone->isClosed(), cylinder ? i == 0 : k == 0) << i;
        // VRML's top, at y = h/2, is VITRAL's z = height
        Vector3Dd translation = cylinder ? zUp(2 * k, 3, 0) : zUp(2 * k, 0, 0);
        expectNear(placed(bodies.get(i), Vector3Dd(0, 0, cone->getHeight())), translation.add(zUp(0, 0.75, 0)));
    }
}

TEST(WrlSceneImporterTest, ImportsFaceSetsWithoutSplittingTheirFaces)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("indexedFaceSets.wrl", &scene);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 8) << diagnosticsText(diagnostics);

    // triangles: the last face has no -1
    TriangleMesh *triangles = dynamic_cast<TriangleMesh *>(bodies.get(0)->getGeometry());
    ASSERT_NE(triangles, nullptr);
    EXPECT_EQ(triangles->getNumVertices(), 4);
    EXPECT_EQ(triangles->getNumTriangles(), 2);
    EXPECT_EQ(triangles->getVertexNormals().size(), 0);

    // quads: a cube with a color per vertex
    QuadMesh *quads = dynamic_cast<QuadMesh *>(bodies.get(1)->getGeometry());
    ASSERT_NE(quads, nullptr);
    EXPECT_EQ(quads->getNumVertices(), 8);
    EXPECT_EQ(quads->getNumQuads(), 6);
    ASSERT_EQ(quads->getVertexColors().size(), 24);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5), 1.0);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5 + 1), 0.0);
    EXPECT_EQ(quads->getVertexColors().get(3 * 5 + 2), 1.0);

    // mixed and concave: polygons kept
    PolygonMesh *mixed = dynamic_cast<PolygonMesh *>(bodies.get(2)->getGeometry());
    ASSERT_NE(mixed, nullptr);
    EXPECT_EQ(mixed->getVertexCount(), 12);
    ASSERT_EQ(mixed->getFaceCount(), 3);
    EXPECT_EQ(mixed->getFace(0).size(), 5);
    EXPECT_EQ(mixed->getFace(1).size(), 4);
    EXPECT_EQ(mixed->getFace(2).size(), 3);
    EXPECT_TRUE(mixed->isConvex());
    EXPECT_FALSE(mixed->isSolid());
    PolygonMesh *concave = dynamic_cast<PolygonMesh *>(bodies.get(3)->getGeometry());
    ASSERT_NE(concave, nullptr);
    EXPECT_EQ(concave->getVertexCount(), 6);
    EXPECT_EQ(concave->getFace(0).size(), 6);
    EXPECT_FALSE(concave->isConvex());

    // faceColors: points 1 and 2 are on faces of different colors, so they are split
    QuadMesh *faceColors = dynamic_cast<QuadMesh *>(bodies.get(4)->getGeometry());
    ASSERT_NE(faceColors, nullptr);
    EXPECT_EQ(faceColors->getNumVertices(), 8);
    EXPECT_EQ(faceColors->getNumQuads(), 2);
    // First face blue (colorIndex 1), second red
    EXPECT_EQ(faceColors->getVertexColors().get(2), 1.0);
    EXPECT_EQ(faceColors->getVertexColors().get(3 * 4), 1.0);
    EXPECT_EQ(faceColors->getQuadIndices().get(4), 6);
    EXPECT_EQ(faceColors->getQuadIndices().get(7), 7);

    // explicitNormals: normals kept; ccw FALSE reverses the faces
    QuadMesh *bent = dynamic_cast<QuadMesh *>(bodies.get(5)->getGeometry());
    ASSERT_NE(bent, nullptr);
    ASSERT_EQ(bent->getVertexNormals().size(), 12);
    EXPECT_EQ(bent->getVertexNormals().get(0), -0.3);
    QuadMesh *clockwise = dynamic_cast<QuadMesh *>(bodies.get(6)->getGeometry());
    ASSERT_NE(clockwise, nullptr);
    EXPECT_EQ(clockwise->getQuadIndices().get(0), 3);
    EXPECT_EQ(clockwise->getQuadIndices().get(3), 0);

    // texturedQuad: texture coordinates through texCoordIndex
    QuadMesh *textured = dynamic_cast<QuadMesh *>(bodies.get(7)->getGeometry());
    ASSERT_NE(textured, nullptr);
    ASSERT_EQ(textured->getVertexUvs().size(), 8);
    EXPECT_EQ(textured->getVertexUvs().get(4), 1.0);
    EXPECT_EQ(textured->getVertexUvs().get(5), 1.0);

    // Only the crease angle without normals is a loss of the face sets
    std::string text = diagnosticsText(diagnostics);
    EXPECT_NE(text.find("creaseAngle is not applied"), std::string::npos) << text;
    EXPECT_EQ(text.find("faces with fewer than 3"), std::string::npos) << text;
    EXPECT_EQ(text.find("IndexedFaceSet is not imported"), std::string::npos) << text;
}

TEST(WrlSceneImporterTest, ImportsElevationGridsAsSurfaces)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("elevationGrid.wrl", &scene);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 2) << diagnosticsText(diagnostics);

    ElevationGridSurface *first = dynamic_cast<ElevationGridSurface *>(bodies.get(0)->getGeometry());
    ASSERT_NE(first, nullptr);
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

    ElevationGridSurface *second = dynamic_cast<ElevationGridSurface *>(bodies.get(1)->getGeometry());
    ASSERT_NE(second, nullptr);
    EXPECT_FALSE(second->isColorPerVertex());
    EXPECT_EQ(second->getColors().size(), 4);

    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_NE(std::string(diagnostics.get(0).getMessage().c_str()).find("creaseAngle"), std::string::npos);
}

TEST(WrlSceneImporterTest, ImportsExtrusionsAsSurfaces)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("extrusion.wrl", &scene);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 4) << diagnosticsText(diagnostics);
    for ( int i = 0; i < 4; i++ ) {
        ASSERT_NE(dynamic_cast<ExtrusionSurface *>(bodies.get(i)->getGeometry()), nullptr) << i;
    }
    ExtrusionSurface *defaults = dynamic_cast<ExtrusionSurface *>(bodies.get(0)->getGeometry());
    EXPECT_EQ(defaults->getCrossSection().size(), 5);
    EXPECT_EQ(defaults->getSpine().size(), 2);
    EXPECT_TRUE(defaults->hasBeginCap());
    ExtrusionSurface *vase = dynamic_cast<ExtrusionSurface *>(bodies.get(1)->getGeometry());
    EXPECT_EQ(vase->getScales().size(), 5);
    EXPECT_FALSE(vase->hasEndCap());
    ExtrusionSurface *twisted = dynamic_cast<ExtrusionSurface *>(bodies.get(3)->getGeometry());
    ASSERT_EQ(twisted->getOrientationAngles().size(), 4);
    EXPECT_EQ(twisted->getOrientationAngles().get(3), 1.5);

    // The ring is closed: its boundary representation is a solid
    ExtrusionSurface *ring = dynamic_cast<ExtrusionSurface *>(bodies.get(2)->getGeometry());
    PolyhedralBoundedSolid *solid = ring->exportToPolyhedralBoundedSolid();
    EXPECT_NE(solid, nullptr);
    delete solid;

    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_NE(std::string(diagnostics.get(0).getMessage().c_str()).find("creaseAngle"), std::string::npos);
}

TEST(WrlSceneImporterTest, ImportsLinesAndPointsWithAPickRadius)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importScene("linesAndPoints.wrl", &scene);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 3) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);

    PolylineSet *first = dynamic_cast<PolylineSet *>(bodies.get(0)->getGeometry());
    ASSERT_NE(first, nullptr);
    ASSERT_EQ(first->getPolylines().size(), 2);
    EXPECT_EQ(first->getPolylines().get(1).size(), 5);
    EXPECT_TRUE(first->isColorPerVertex());
    ASSERT_EQ(first->getColors().size(), 8);
    EXPECT_EQ(first->getColors().get(4).r(), 0.0);
    EXPECT_EQ(first->getColors().get(4).b(), 1.0);
    // A two hundredth of the diagonal of the points' box, 3 x 3
    EXPECT_NEAR(first->getPickRadius(), std::sqrt(18.0) / 200.0, 1e-12);
    EXPECT_EQ(first->getSegmentCount(), 3 + 4);

    PolylineSet *second = dynamic_cast<PolylineSet *>(bodies.get(1)->getGeometry());
    ASSERT_NE(second, nullptr);
    EXPECT_FALSE(second->isColorPerVertex());
    ASSERT_EQ(second->getColors().size(), 2);
    EXPECT_EQ(second->getColors().get(1).b(), 1.0);

    PointCloud *cloud = dynamic_cast<PointCloud *>(bodies.get(2)->getGeometry());
    ASSERT_NE(cloud, nullptr);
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
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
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
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 1) << diagnosticsText(diagnostics);
    PolylineSet *lines = dynamic_cast<PolylineSet *>(bodies.get(0)->getGeometry());
    ASSERT_NE(lines, nullptr);
    // Point 1 is green in the first polyline and blue in the second: it is split
    ASSERT_EQ(lines->getPoints().size(), 4);
    EXPECT_EQ(lines->getPolylines().get(1).get(0), 3);
    EXPECT_EQ(lines->getColors().get(1).g(), 1.0);
    EXPECT_EQ(lines->getColors().get(3).b(), 1.0);
    EXPECT_EQ(lines->getColors().get(2).r(), 1.0);
    EXPECT_EQ(bodies.get(0)->getMaterial()->getDiffuse().r(), 0.0);
    EXPECT_EQ(bodies.get(0)->getMaterial()->getEmission().g(), 0.5);
    // The single point and the index out of range
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_NE(std::string(diagnostics.get(0).getMessage().c_str()).find("are dropped: 2"), std::string::npos);
}

TEST(WrlSceneImporterTest, ImportsNonUniformScales)
{
    // As in NIST's TextureTransform tests: the inverse of this placement used to
    // end in a last row off [0 0 0 1] by a rounding, and the Shape was left out
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Transform {\n"
        "  scale 0.615111 0.615111 0.615112\n"
        "  translation -8 -3 2\n"
        "  children Shape { geometry Box { } }\n"
        "}\n", &scene);
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    ASSERT_EQ(bodies.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    expectNear(placed(bodies.get(0), Vector3Dd(1, 1, 1)), zUp(-8 + 0.615111, -3 + 0.615111, 2 + 0.615112));
}

TEST(WrlSceneImporterTest, ReportsTheGeometryDataThatCanNotBeUsed)
{
    const char *const cases[][3] = {
        { "IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 -1 0 1 9 -1 ] }", "0",
            "line 2: warning: 2 faces with fewer than 3 vertices or indexes out of range are dropped\nline 2: warning: IndexedFaceSet without valid faces is not imported\n" },
        { "IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 2 ] color Color { color [ 1 0 0 ] } colorIndex [ 0 5 0 ] }", "1",
            "line 2: warning: normal, color or texture coordinate indexes out of range are ignored\n" },
        { "ElevationGrid { xDimension 2 zDimension 2 height [ 0 1 2 ] }", "0",
            "line 2: warning: ElevationGrid whose height, color, normal or texCoord sizes do not match the grid is not imported\n" },
        { "IndexedLineSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 9 -1 ] }", "0",
            "line 2: warning: IndexedLineSet polylines with fewer than 2 points or indexes out of range are dropped: 1\nline 2: warning: IndexedLineSet without valid polylines is not imported\n" },
        { "IndexedLineSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 -1 ] color Color { color [ 1 0 0 ] } colorIndex [ 0 5 -1 ] }", "1",
            "line 2: warning: IndexedLineSet colorIndex out of range: those points are white\n" },
        { "PointSet { }", "0",
            "line 2: warning: PointSet without points is not imported\n" },
        { "PointSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } color Color { color [ 1 0 0 ] } }", "1",
            "line 2: warning: PointSet with fewer colors than points: its colors are left out\n" },
        { "PointSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } color Color { color [ 1 0 0, 0 1 0, 0 0 1, 1 1 1 ] } }", "1",
            "" },
        { "Text { string \"hello\" }", "0",
            "line 2: warning: Text is not imported yet\n" }
    };
    for ( const char *const *each : cases ) {
        SCOPED_TRACE(each[0]);
        SimpleScene scene;
        java::ArrayList<WrlDiagnostic> diagnostics = importText(
            std::string("#VRML V2.0 utf8\nShape { geometry ") + each[0] + " }\n", &scene);
        EXPECT_EQ(std::to_string(scene.getSimpleBodies().size()), each[1]);
        EXPECT_EQ(diagnosticsText(diagnostics), each[2]);
    }
}

TEST(WrlSceneImporterTest, KeepsColorsAndTextureCoordinatesOfTriangles)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Shape { geometry IndexedFaceSet {\n"
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n"
        "  coordIndex [ 0 1 2 -1 ]\n"
        "  color Color { color [ 1 0 0, 0 1 0, 0 0 1 ] }\n"
        "  texCoord TextureCoordinate { point [ 0 0, 0.5 0, 0 0.25 ] }\n"
        "} }\n", &scene);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1) << diagnosticsText(diagnostics);
    TriangleMesh *mesh = dynamic_cast<TriangleMesh *>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr);
    const double colors[] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    const double uvs[] = { 0, 0, 0.5, 0, 0, 0.25 };
    ASSERT_EQ(mesh->getVertexColors().size(), 9);
    ASSERT_EQ(mesh->getVertexUvs().size(), 6);
    for ( int i = 0; i < 9; i++ ) {
        EXPECT_EQ(mesh->getVertexColors().get(i), colors[i]) << i;
    }
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(mesh->getVertexUvs().get(i), uvs[i]) << i;
    }
}

TEST(WrlSceneImporterTest, CornersOfTheSameColorShareTheCopyOfAPoint)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Shape { geometry IndexedLineSet {\n"
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 2 0 0 ] }\n"
        "  coordIndex [ 0 1 -1 2 1 -1 0 1 -1 ]\n"
        "  color Color { color [ 1 0 0, 0 1 0 ] }\n"
        "  colorIndex [ 0 0 -1 1 1 -1 0 1 -1 ]\n"
        "} }\n", &scene);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1) << diagnosticsText(diagnostics);
    PolylineSet *lines = dynamic_cast<PolylineSet *>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(lines, nullptr);
    // Point 1 is red and green: one copy, used by the last two polylines
    EXPECT_EQ(lines->getPoints().size(), 4);
    EXPECT_EQ(lines->getPolylines().get(0).get(1), 1);
    EXPECT_EQ(lines->getPolylines().get(1).get(1), 3);
    EXPECT_EQ(lines->getPolylines().get(2).get(1), 3);
}

TEST(WrlSceneImporterTest, PixelTexturesOfOneAndTwoComponentsAreGray)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Shape { appearance Appearance { material Material { } texture PixelTexture { image 1 2 1 0x20 0x40 } }\n"
        "  geometry Sphere { } }\n"
        "Shape { appearance Appearance { material Material { } texture PixelTexture { image 1 1 2 0x8033 } }\n"
        "  geometry Sphere { } }\n"
        "Shape { appearance Appearance { material Material { } texture PixelTexture { } }\n"
        "  geometry Sphere { } }\n", &scene);
    ASSERT_EQ(scene.getSimpleBodies().size(), 3) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    // SFImage starts at the lower left; the top row of a VITRAL image is the first
    Image *gray = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_NE(gray, nullptr);
    RGBPixel pixel;
    gray->getPixelRgb(0, 1, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getR()), 0x20);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getB()), 0x20);
    gray->getPixelRgb(0, 0, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getG()), 0x40);
    RGBAImageUncompressed *withAlpha =
        dynamic_cast<RGBAImageUncompressed *>(scene.getSimpleBodies().get(1)->getTexture());
    ASSERT_NE(withAlpha, nullptr);
    RGBAPixel texel;
    withAlpha->getPixelRgba(0, 0, &texel);
    EXPECT_EQ(static_cast<unsigned char>(texel.getR()), 0x80);
    EXPECT_EQ(static_cast<unsigned char>(texel.getG()), 0x80);
    EXPECT_EQ(static_cast<unsigned char>(texel.getB()), 0x80);
    EXPECT_EQ(static_cast<unsigned char>(texel.getA()), 0x33);
    // The default image, 0 0 0, has no pixels
    EXPECT_EQ(scene.getSimpleBodies().get(2)->getTexture(), nullptr);
}

TEST(WrlSceneImporterTest, ReportsTheTextureFeaturesThatAreNotApplied)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "Shape { appearance Appearance { textureTransform TextureTransform { scale 2 2 }\n"
        "  texture DEF T PixelTexture { repeatS FALSE image 1 1 1 0x20 } }\n"
        "  geometry Box { } }\n"
        "Shape { appearance Appearance { material Material { } texture USE T }\n"
        "  geometry IndexedFaceSet { coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] } coordIndex [ 0 1 2 ] } }\n",
        &scene);
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    std::string text = diagnosticsText(diagnostics);
    EXPECT_NE(text.find("line 2: warning: TextureTransform is not applied\n"), std::string::npos) << text;
    EXPECT_NE(text.find("line 3: warning: texture clamping (repeatS or repeatT FALSE) is not applied\n"),
        std::string::npos) << text;
    EXPECT_NE(text.find("line 2: warning: an unlit texture is imported as a lit diffuse one\n"),
        std::string::npos) << text;
    EXPECT_NE(text.find("line 4: warning: Box takes its texture with VITRAL's texture coordinates, "
        "which differ from VRML's\n"), std::string::npos) << text;
    EXPECT_NE(text.find("line 6: warning: IndexedFaceSet without texCoord has no texture coordinates: "
        "VRML's default mapping is not generated yet\n"), std::string::npos) << text;
    EXPECT_EQ(diagnostics.size(), 5) << text;
}

TEST(WrlSceneImporterTest, OnlyTheFirstBackgroundAndTheLightsThatAreOnAreImported)
{
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics = importText(
        "#VRML V2.0 utf8\n"
        "PointLight { on FALSE }\n"
        "PointLight { location 1 2 3 }\n"
        "Background { skyColor [ 1 0 0, 0 0 1 ] skyAngle 1.5 frontUrl \"front.png\" }\n"
        "Background { skyColor 0 1 0 }\n"
        "Inline { url \"other.wrl\" }\n", &scene);
    ASSERT_EQ(scene.getLights().size(), 1);
    expectNear(scene.getLights().get(0)->getPosition(), zUp(1, 2, 3));
    ASSERT_NE(scene.getActiveBackground(), nullptr);
    expectColor(scene.getActiveBackground()->colorInDireccion(Vector3Dd(0, 0, 1)), 1, 0, 0);
    EXPECT_EQ(diagnosticsText(diagnostics),
        "line 4: warning: the sky and ground gradients of Background give only the first sky color\n"
        "line 4: warning: a Background panorama with fewer than six images is left out\n"
        "line 6: warning: Inline is left out: there is no resource provider\n");
}
