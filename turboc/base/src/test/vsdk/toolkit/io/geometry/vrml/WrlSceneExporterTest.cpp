#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/String.h"
#include <math.h>
#include <typeinfo>
#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

const double TOLERANCE = 1e-9;

static String
write(const WrlDocument &document, int significantDigits)
{
    ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target, significantDigits));
    delete target;
    // The text of the bytes, which have no zero
    output.write(0);
    return String(((const char *)(output.toByteArray())));
}

/// The scene as VRML text; the losses go to the diagnostics
static String
exportText(const SimpleScene &scene, ArrayList<WrlDiagnostic> *diagnostics,
    const WrlExportConfiguration &configuration = WrlExportConfiguration())
{
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnostics);
    String text = write(*document, configuration.getSignificantDigits());
    delete document;
    return text;
}

static WrlDocument *
read(const String &text, ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        ((const unsigned char *)(text.c_str())), text.length());
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    EXPECT_NE(document, NULL);
    return document;
}

static ArrayList<WrlDiagnostic>
importText(const String &text, SimpleScene *scene)
{
    ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = read(text, &diagnostics);
    if ( document != NULL ) {
        WrlSceneImporter::importScene(*document, String(), NULL, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

static ArrayList<WrlDiagnostic>
importFile(const char *name, SimpleScene *scene)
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
    if ( document != NULL ) {
        WrlSceneImporter::importScene(*document, url.c_str(), NULL, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

static BOOLEAN
contains(const String &text, const char *part)
{
    return text.indexOf(part) != -1;
}

static int
occurrences(const String &text, const char *part)
{
    int count = 0;
    int at;
    for ( at = text.indexOf(part); at != -1; at = text.indexOf(part, at + 1) ) {
        count++;
    }
    return count;
}

static BOOLEAN
reported(const ArrayList<WrlDiagnostic> &diagnostics, const char *part)
{
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        if ( contains(diagnostics.get(i).getMessage().c_str(), part) ) {
            return TRUE;
        }
    }
    return FALSE;
}

static void
expectNear(const Vector3Dd &a, const Vector3Dd &b, double tolerance = TOLERANCE)
{
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

static void
expectColorNear(const ColorRgb &a, const ColorRgb &b)
{
    EXPECT_NEAR(a.r(), b.r(), TOLERANCE);
    EXPECT_NEAR(a.g(), b.g(), TOLERANCE);
    EXPECT_NEAR(a.b(), b.b(), TOLERANCE);
}

static void
expectMatrixNear(const Matrix4x4d &a, const Matrix4x4d &b, double tolerance = TOLERANCE)
{
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            EXPECT_NEAR(a.get(row, column), b.get(row, column), tolerance);
        }
    }
}

static Matrix4x4d
affineInverse(const Matrix4x4d &forward)
{
    Matrix4x4d inverse = forward.inverse();
    double values[4][4];
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            values[row][column] = row < 3 ? inverse.get(row, column) : (column < 3 ? 0.0 : 1.0);
        }
    }
    return Matrix4x4d(values);
}

/// A different placement for each body, with rotations and a non-uniform scale along rotated axes
static Matrix4x4d
placementOf(int index)
{
    return Matrix4x4d().translation(index, 2.0 - index, 0.5 * index)
        .multiply(Matrix4x4d().axisRotation(0.3 + 0.2 * index, Vector3Dd(1, 2, 3).normalized()))
        .multiply(Matrix4x4d().scale(1.0 + 0.1 * index, 2.0, 0.5))
        .multiply(Matrix4x4d().axisRotation(0.4, Vector3Dd(0, 1, 1).normalized()));
}

static SimpleMaterial *
materialOf(int index)
{
    ColorRgb diffuse(0.8, 0.1 * index, 0.3);
    return new SimpleMaterial(SimpleMaterial()
        .withName(String("paint") + String::valueOf(index))
        .withAmbient(ColorRgb(0.25 * diffuse.r(), 0.25 * diffuse.g(), 0.25 * diffuse.b()))
        .withDiffuse(diffuse)
        .withSpecular(ColorRgb(0.5, 0.5, 0.5))
        .withEmission(ColorRgb(0.0, 0.05, 0.0))
        .withPhongExponent(32.0)
        .withOpacity(0.75));
}

static SimpleBody *
addBody(SimpleScene *scene, Geometry *geometry, const Matrix4x4d &placement, const char *name)
{
    SimpleBody *body = new SimpleBody();
    body->setGeometry(geometry);
    EXPECT_EQ(body->setAffinePlacement(placement, affineInverse(placement)), AffinePlacementStatus::Valid);
    body->setName(name);
    scene->addBody(body);
    return body;
}

static ArrayList<Vector3Dd>
vectors(const double *values, int count)
{
    ArrayList<Vector3Dd> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(Vector3Dd(values[3 * i], values[3 * i + 1], values[3 * i + 2]));
    }
    return list;
}

/// The `count` values given (no initializer lists in C++98)
static ArrayList<int>
indexes(int count, const int *values)
{
    ArrayList<int> list;
    int i;
    for ( i = 0; i < count; i++ ) {
        list.add(values[i]);
    }
    return list;
}

static TriangleMesh *
tetrahedron()
{
    const double points[] = { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    const int triangles[] = { 0, 2, 1, 0, 1, 3, 0, 3, 2, 1, 2, 3 };
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(4);
    int i;
    for ( i = 0; i < 12; i++ ) {
        mesh->getVertexPositions().set(i, points[i]);
    }
    mesh->initTriangleArrays(4);
    for ( i = 0; i < 12; i++ ) {
        mesh->getTriangleIndexes().set(i, triangles[i]);
    }
    mesh->calculateNormals();
    return mesh;
}

static QuadMesh *
cube()
{
    const double points[] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1 };
    QuadMesh *mesh = new QuadMesh();
    mesh->initVertexPositionsArray(8);
    for ( int i = 0; i < 24; i++ ) {
        mesh->getVertexPositions().set(i, points[i]);
    }
    mesh->initQuadArrays(6);
    mesh->setQuadAt(0, 0, 3, 2, 1);
    mesh->setQuadAt(1, 4, 5, 6, 7);
    mesh->setQuadAt(2, 0, 1, 5, 4);
    mesh->setQuadAt(3, 1, 2, 6, 5);
    mesh->setQuadAt(4, 2, 3, 7, 6);
    mesh->setQuadAt(5, 3, 0, 4, 7);
    return mesh;
}

/// A pentagon and a triangle with a color per vertex
static PolygonMesh *
polygons()
{
    const double points[] = { 0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0, 1, 1, 1 };
    ArrayList<ArrayList<int> > faces;
    const int pentagon[] = { 0, 1, 2, 3, 4 };
    const int triangle[] = { 1, 5, 2 };
    faces.add(indexes(5, pentagon));
    faces.add(indexes(3, triangle));
    ArrayList<ColorRgb> colors;
    for ( int i = 0; i < 6; i++ ) {
        colors.add(ColorRgb(0.1 * i, 0.5, 1.0 - 0.1 * i));
    }
    return new PolygonMesh(vectors(points, 6), faces, ArrayList<Vector3Dd>(), colors,
        ArrayList<Vector2Dd>(), FALSE, FALSE, 0.0);
}

static ElevationGridSurface *
grid()
{
    ArrayList<double> heights;
    const double values[] = { 0, 0.5, 1, 0.25, 0.75, 0 };
    int i;
    for ( i = 0; i < 6; i++ ) {
        heights.add(values[i]);
    }
    return new ElevationGridSurface(3, 2, 0.5, 0.25, heights);
}

static ExtrusionSurface *
extrusion()
{
    ArrayList<Vector2Dd> section;
    section.add(Vector2Dd(1, 1));
    section.add(Vector2Dd(1, -1));
    section.add(Vector2Dd(-1, -1));
    section.add(Vector2Dd(-1, 1));
    section.add(Vector2Dd(1, 1));
    const double spine[] = { 0, 0, 0, 0, 1, 0, 1, 2, 0 };
    ArrayList<Vector2Dd> scales;
    scales.add(Vector2Dd(1, 1));
    scales.add(Vector2Dd(0.5, 0.5));
    scales.add(Vector2Dd(0.25, 0.5));
    ArrayList<Vector3Dd> axes;
    axes.add(Vector3Dd(0, 1, 0));
    ArrayList<double> angles;
    angles.add(0.3);
    return new ExtrusionSurface(section, vectors(spine, 3), scales, axes, angles, TRUE, FALSE, TRUE, TRUE, FALSE, 0.0);
}

static PolylineSet *
lines()
{
    const double points[] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1 };
    ArrayList<ArrayList<int> > polylines;
    const int first[] = { 0, 1, 2 };
    const int second[] = { 2, 3 };
    polylines.add(indexes(3, first));
    polylines.add(indexes(2, second));
    ArrayList<ColorRgb> colors;
    colors.add(ColorRgb(1, 0, 0));
    colors.add(ColorRgb(0, 0, 1));
    return new PolylineSet(vectors(points, 4), polylines, colors, FALSE, 0.01);
}

static PointCloud *
cloud()
{
    const double points[] = { 0, 0, 0, 1, 2, 3, -1, 0.5, 2 };
    ArrayList<ColorRgb> colors;
    colors.add(ColorRgb(1, 0, 0));
    colors.add(ColorRgb(0, 1, 0));
    colors.add(ColorRgb(0, 0, 1));
    return new PointCloud(vectors(points, 3), colors, 0.02);
}

static void
expectSameMesh(const ArrayList<double> &a, const ArrayList<double> &b)
{
    ASSERT_EQ(a.size(), b.size());
    for ( long i = 0; i < a.size(); i++ ) {
        EXPECT_NEAR(a.get(i), b.get(i), TOLERANCE);
    }
}

/// The bounds of a geometry; those of a QuadMesh, which does not give them, from its points
static GeometryBounds
boundsOf(Geometry *geometry)
{
    GeometryBounds bounds;
    geometry->getBounds(bounds);
    QuadMesh *quads = (geometry != NULL && geometry->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)geometry : (QuadMesh *)NULL);
    if ( bounds.getKind() == GeometryBounds::Kind::Unsupported && quads != NULL ) {
        const ArrayList<double> &p = quads->getVertexPositions();
        Vector3Dd minimum(p.get(0), p.get(1), p.get(2));
        Vector3Dd maximum = minimum;
        for ( long i = 3; i + 2 < p.size(); i += 3 ) {
            minimum = Vector3Dd(Cpp98Support::fmin(minimum.x(), p.get(i)), Cpp98Support::fmin(minimum.y(), p.get(i + 1)),
                Cpp98Support::fmin(minimum.z(), p.get(i + 2)));
            maximum = Vector3Dd(Cpp98Support::fmax(maximum.x(), p.get(i)), Cpp98Support::fmax(maximum.y(), p.get(i + 1)),
                Cpp98Support::fmax(maximum.z(), p.get(i + 2)));
        }
        bounds.setFinite(minimum, maximum);
    }
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    return bounds;
}

static void
expectBounds(Geometry *geometry, const Vector3Dd &minimum, const Vector3Dd &maximum, double tolerance = TOLERANCE)
{
    GeometryBounds bounds = boundsOf(geometry);
    expectNear(bounds.getMinimum(), minimum, tolerance);
    expectNear(bounds.getMaximum(), maximum, tolerance);
}

/// Six times the volume that the quads enclose: positive when they face outside
static double
signedVolume(QuadMesh *mesh)
{
    const ArrayList<double> &p = mesh->getVertexPositions();
    const ArrayList<int> &q = mesh->getQuadIndices();
    double volume = 0;
    for ( long i = 0; i < q.size(); i += 4 ) {
        for ( int k = 1; k < 3; k++ ) {
            Vector3Dd a(p.get(3 * q.get(i)), p.get(3 * q.get(i) + 1), p.get(3 * q.get(i) + 2));
            Vector3Dd b(p.get(3 * q.get(i + k)), p.get(3 * q.get(i + k) + 1), p.get(3 * q.get(i + k) + 2));
            Vector3Dd c(p.get(3 * q.get(i + k + 1)), p.get(3 * q.get(i + k + 1) + 1), p.get(3 * q.get(i + k + 1) + 2));
            volume += a.dotProduct(b.crossProduct(c));
        }
    }
    return volume;
}


TEST(WrlSceneExporterTest, EveryGeometryClassSurvivesARoundTrip)
{
    SimpleScene scene;
    Geometry *geometries[] = {
        new Sphere(1.5), new Box(Vector3Dd(-1, 0, 2), Vector3Dd(1, 3, 5)), new Cone(1, 1, 2, TRUE, FALSE, TRUE),
        new Cone(1.5, 0, 3, TRUE, TRUE, FALSE), tetrahedron(), cube(), polygons(), grid(), extrusion(), lines(),
        cloud()
    };
    const int count = sizeof(geometries) / sizeof(geometries[0]);
    int i;
    for ( i = 0; i < count; i++ ) {
        String name = String("body") + String::valueOf((long)i);
        SimpleBody *body = addBody(&scene, geometries[i], placementOf(i), name.c_str());
        body->setMaterial(materialOf(i));
    }
    ArrayList<WrlDiagnostic> exportDiagnostics;
    String text = exportText(scene, &exportDiagnostics);
    EXPECT_EQ(exportDiagnostics.size(), 0);

    SimpleScene imported;
    ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
    EXPECT_EQ(importDiagnostics.size(), 0);
    const ArrayList<SimpleBody *> &bodies = imported.getSimpleBodies();
    ASSERT_EQ(bodies.size(), count);

    for ( i = 0; i < count; i++ ) {
        SimpleBody *body = bodies.get(i);
        EXPECT_TRUE(body->getName().equals(scene.getSimpleBodies().get(i)->getName()));
        if ( i != 1 ) {
            // The Box is centred again, so its placement changes (checked below)
            expectMatrixNear(body->getAffinePlacement(), placementOf(i));
        }
        const SimpleMaterial *original = scene.getSimpleBodies().get(i)->getMaterial();
        const SimpleMaterial *material = body->getMaterial();
        ASSERT_NE(material, NULL);
        EXPECT_TRUE(material->getName().equals(original->getName()));
        expectColorNear(material->getEmission(), original->getEmission());
        EXPECT_NEAR(material->getOpacity(), original->getOpacity(), TOLERANCE);
        if ( i < 9 ) {
            expectColorNear(material->getAmbient(), original->getAmbient());
            expectColorNear(material->getDiffuse(), original->getDiffuse());
            expectColorNear(material->getSpecular(), original->getSpecular());
            EXPECT_NEAR(material->getPhongExponent(), original->getPhongExponent(), TOLERANCE);
        }
    }

    Sphere *sphere = ((bodies.get(0)->getGeometry()) != NULL && (bodies.get(0)->getGeometry())->instanceOf(Sphere::CLASS) ? (Sphere *)(bodies.get(0)->getGeometry()) : (Sphere *)NULL);
    ASSERT_NE(sphere, NULL);
    EXPECT_NEAR(sphere->getRadius(), 1.5, TOLERANCE);

    Box *box = ((bodies.get(1)->getGeometry()) != NULL && (bodies.get(1)->getGeometry())->instanceOf(Box::CLASS) ? (Box *)(bodies.get(1)->getGeometry()) : (Box *)NULL);
    ASSERT_NE(box, NULL);
    expectNear(box->getSize(), Vector3Dd(2, 3, 3));
    expectNear(bodies.get(1)->getAffinePlacement().multiply(box->getCenter()),
        placementOf(1).multiply(Vector3Dd(0, 1.5, 3.5)));

    Cone *cylinder = ((bodies.get(2)->getGeometry()) != NULL && (bodies.get(2)->getGeometry())->instanceOf(Cone::CLASS) ? (Cone *)(bodies.get(2)->getGeometry()) : (Cone *)NULL);
    ASSERT_NE(cylinder, NULL);
    EXPECT_NEAR(cylinder->getTopRadius(), 1.0, TOLERANCE);
    EXPECT_NEAR(cylinder->getHeight(), 2.0, TOLERANCE);
    EXPECT_TRUE(cylinder->hasSide());
    EXPECT_FALSE(cylinder->hasBottom());
    EXPECT_TRUE(cylinder->hasTop());

    Cone *cone = ((bodies.get(3)->getGeometry()) != NULL && (bodies.get(3)->getGeometry())->instanceOf(Cone::CLASS) ? (Cone *)(bodies.get(3)->getGeometry()) : (Cone *)NULL);
    ASSERT_NE(cone, NULL);
    EXPECT_NEAR(cone->getBottomRadius(), 1.5, TOLERANCE);
    EXPECT_EQ(cone->getTopRadius(), 0.0);
    EXPECT_TRUE(cone->hasBottom());

    TriangleMesh *triangles = ((bodies.get(4)->getGeometry()) != NULL && (bodies.get(4)->getGeometry())->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)(bodies.get(4)->getGeometry()) : (TriangleMesh *)NULL);
    ASSERT_NE(triangles, NULL);
    TriangleMesh *reference = tetrahedron();
    expectSameMesh(triangles->getVertexPositions(), reference->getVertexPositions());
    delete reference;
    EXPECT_EQ(triangles->getNumTriangles(), 4);
    EXPECT_EQ(triangles->getVertexNormals().size(), 12);

    QuadMesh *quads = ((bodies.get(5)->getGeometry()) != NULL && (bodies.get(5)->getGeometry())->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)(bodies.get(5)->getGeometry()) : (QuadMesh *)NULL);
    ASSERT_NE(quads, NULL);
    EXPECT_EQ(quads->getNumQuads(), 6);
    EXPECT_GT(signedVolume(quads), 0.0);

    PolygonMesh *mesh = ((bodies.get(6)->getGeometry()) != NULL && (bodies.get(6)->getGeometry())->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)(bodies.get(6)->getGeometry()) : (PolygonMesh *)NULL);
    ASSERT_NE(mesh, NULL);
    ASSERT_EQ(mesh->getFaceCount(), 2);
    EXPECT_EQ(mesh->getFace(0).size(), 5);
    EXPECT_FALSE(mesh->isConvex());
    EXPECT_FALSE(mesh->isSolid());
    ASSERT_TRUE(mesh->hasColors());
    expectColorNear(mesh->getColor(5), ColorRgb(0.5, 0.5, 0.5));

    ElevationGridSurface *elevation = ((bodies.get(7)->getGeometry()) != NULL && (bodies.get(7)->getGeometry())->instanceOf(ElevationGridSurface::CLASS) ? (ElevationGridSurface *)(bodies.get(7)->getGeometry()) : (ElevationGridSurface *)NULL);
    ASSERT_NE(elevation, NULL);
    EXPECT_EQ(elevation->getXDimension(), 3);
    EXPECT_EQ(elevation->getZDimension(), 2);
    EXPECT_EQ(elevation->getZSpacing(), 0.25);
    EXPECT_EQ(elevation->getHeight(1, 1), 0.75);

    ExtrusionSurface *swept = ((bodies.get(8)->getGeometry()) != NULL && (bodies.get(8)->getGeometry())->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)(bodies.get(8)->getGeometry()) : (ExtrusionSurface *)NULL);
    ASSERT_NE(swept, NULL);
    EXPECT_EQ(swept->getSpine().size(), 3);
    EXPECT_EQ(swept->getScales().size(), 3);
    EXPECT_EQ(swept->getOrientationAngles().get(0), 0.3);
    EXPECT_TRUE(swept->hasBeginCap());
    EXPECT_FALSE(swept->hasEndCap());
    EXPECT_FALSE(swept->isSolid());

    PolylineSet *polylines = ((bodies.get(9)->getGeometry()) != NULL && (bodies.get(9)->getGeometry())->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)(bodies.get(9)->getGeometry()) : (PolylineSet *)NULL);
    ASSERT_NE(polylines, NULL);
    EXPECT_EQ(polylines->getPoints().size(), 4);
    EXPECT_EQ(polylines->getPolylines().size(), 2);
    EXPECT_FALSE(polylines->isColorPerVertex());
    expectColorNear(polylines->getColors().get(1), ColorRgb(0, 0, 1));

    PointCloud *points = ((bodies.get(10)->getGeometry()) != NULL && (bodies.get(10)->getGeometry())->instanceOf(PointCloud::CLASS) ? (PointCloud *)(bodies.get(10)->getGeometry()) : (PointCloud *)NULL);
    ASSERT_NE(points, NULL);
    EXPECT_EQ(points->getPoints().size(), 3);
    expectNear(points->getPoints().get(1), Vector3Dd(1, 2, 3));
    expectColorNear(points->getColors().get(2), ColorRgb(0, 0, 1));
}

TEST(WrlSceneExporterTest, SharedGeometryMaterialAndTextureAreWrittenOnce)
{
    SimpleScene scene;
    Sphere *sphere = new Sphere(1.0);
    SimpleMaterial *material = materialOf(1);
    RGBImageUncompressed *image = new RGBImageUncompressed();
    image->init(2, 2);
    image->putPixel(0, 0, ((char)(255)), 0, 0);
    image->putPixel(1, 0, 0, ((char)(200)), 0);
    image->putPixel(0, 1, 0, 0, ((char)(100)));
    image->putPixel(1, 1, 10, 20, 30);
    scene.addImage(image);
    SimpleBody *first = addBody(&scene, sphere, placementOf(0), "first");
    first->setMaterial(material);
    first->setTextureReference(image);
    SimpleBody *second = new SimpleBody();
    second->setGeometryReference(sphere);
    second->setAffinePlacement(placementOf(2), affineInverse(placementOf(2)));
    second->setMaterialReference(material);
    second->setTextureReference(image);
    scene.addBody(second);

    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics);
    EXPECT_EQ(occurrences(text, "USE"), 3);
    EXPECT_EQ(occurrences(text, "PixelTexture"), 1);
    // SFImage starts at the lower left: the last row of the VITRAL image
    ASSERT_NE(text.indexOf("0x000064"), -1);
    EXPECT_LT(text.indexOf("0x000064"), text.indexOf("0xFF0000"));

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 2);
    SimpleBody *a = imported.getSimpleBodies().get(0);
    SimpleBody *b = imported.getSimpleBodies().get(1);
    EXPECT_EQ(a->getGeometry(), b->getGeometry());
    EXPECT_EQ(a->getTexture(), b->getTexture());
    ASSERT_NE(a->getTexture(), NULL);
    RGBPixel pixel;
    a->getTexture()->getPixelRgb(1, 0, &pixel);
    EXPECT_EQ(((unsigned char)(pixel.getG())), 200);
    a->getTexture()->getPixelRgb(1, 1, &pixel);
    EXPECT_EQ(((unsigned char)(pixel.getB())), 30);
    expectMatrixNear(b->getAffinePlacement(), placementOf(2));
}

TEST(WrlSceneExporterTest, LightsCamerasAndBackgroundSurviveARoundTrip)
{
    SimpleScene scene;
    PointLight *point = new PointLight(Vector3Dd(1, 2, 3), ColorRgb(0.5, 0.25, 1.0));
    point->setName("lamp");
    scene.addLight(point);
    SpotLight *spot = new SpotLight(Vector3Dd(0, 0, 5), Vector3Dd(1, 0, 4), ColorRgb(0.2, 0.2, 0.2), 0.0,
        cos(0.3), cos(0.5));
    scene.addLight(spot);
    scene.addLight(new DirectionalLight(Vector3Dd(0, -1, -1), ColorRgb(2.0, 1.0, 1.0)));

    Camera *overview = new Camera();
    overview->setName("overview");
    scene.addCamera(overview);
    Camera *close = new Camera();
    close->setPosition(Vector3Dd(3, -4, 2));
    close->setFocusedPositionDirect(Vector3Dd(0, 0, 1));
    close->setName("close");
    scene.addCamera(close);
    scene.setActiveCameraIndex(1);

    SimpleBackground *background = new SimpleBackground();
    background->setColor(0.1, 0.2, 0.3);
    scene.addBackground(background);
    scene.setActiveBackgroundIndex(0);

    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "intensity above 1"));

    SimpleScene imported;
    ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
    EXPECT_EQ(importDiagnostics.size(), 0);
    ASSERT_EQ(imported.getLights().size(), 3);

    const PointLight *lamp = ((imported.getLights().get(0)) != NULL && (imported.getLights().get(0))->instanceOf(PointLight::CLASS) ? (const PointLight *)(imported.getLights().get(0)) : (const PointLight *)NULL);
    ASSERT_NE(lamp, NULL);
    EXPECT_TRUE(lamp->getName().equals("lamp"));
    expectNear(lamp->getPosition(), Vector3Dd(1, 2, 3));
    expectColorNear(lamp->getEmission(), ColorRgb(0.5, 0.25, 1.0));

    const SpotLight *beam = ((imported.getLights().get(1)) != NULL && (imported.getLights().get(1))->instanceOf(SpotLight::CLASS) ? (const SpotLight *)(imported.getLights().get(1)) : (const SpotLight *)NULL);
    ASSERT_NE(beam, NULL);
    expectNear(beam->getPosition(), Vector3Dd(0, 0, 5));
    expectNear(beam->getPointsAt().subtract(beam->getPosition()).normalized(), Vector3Dd(1, 0, -1).normalized());
    EXPECT_NEAR(beam->getRadius(), cos(0.3), TOLERANCE);
    EXPECT_NEAR(beam->getFalloff(), cos(0.5), TOLERANCE);

    const DirectionalLight *sun = ((imported.getLights().get(2)) != NULL && (imported.getLights().get(2))->instanceOf(DirectionalLight::CLASS) ? (const DirectionalLight *)(imported.getLights().get(2)) : (const DirectionalLight *)NULL);
    ASSERT_NE(sun, NULL);
    expectNear(sun->getPosition(), Vector3Dd(0, -1, -1).normalized());
    expectColorNear(sun->getEmission(), ColorRgb(2.0, 1.0, 1.0));

    // The active camera is written first, as the bound Viewpoint
    ASSERT_EQ(imported.getCameras().size(), 2);
    Camera *first = imported.getCameras().get(0);
    EXPECT_TRUE(first->getName().equals("close"));
    expectNear(first->getPosition(), close->getPosition());
    expectNear(first->getFront(), close->getFront());
    // The importer gives an up direction orthogonal to the front one
    Vector3Dd front = close->getFront().normalized();
    expectNear(first->getUp(), close->getUp().subtract(front.multiply(close->getUp().dotProduct(front))).normalized());
    EXPECT_NEAR(first->getFov(), close->getFov(), TOLERANCE);
    expectNear(imported.getCameras().get(1)->getFront(), overview->getFront());

    ASSERT_NE(imported.getActiveBackground(), NULL);
    ColorRgb sky = imported.getActiveBackground()->colorInDireccion(Vector3Dd(0, 0, 1));
    expectColorNear(sky, ColorRgb(0.1, 0.2, 0.3));
}

TEST(WrlSceneExporterTest, PlacementWithAReflectionIsWrittenAlreadyPlaced)
{
    SimpleScene scene;
    Matrix4x4d mirror = Matrix4x4d().translation(1, 2, 3).multiply(Matrix4x4d().scale(1, -1, 2));
    addBody(&scene, new Box(Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1)), mirror, "mirrored");
    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "reflection"));

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1);
    SimpleBody *body = imported.getSimpleBodies().get(0);
    QuadMesh *quads = (body->getGeometry() != NULL && body->getGeometry()->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)body->getGeometry() : (QuadMesh *)NULL);
    ASSERT_NE(quads, NULL);
    EXPECT_EQ(quads->getNumQuads(), 6);
    // The points are written in the Y up coordinates of the file, which the importer turns back to Z up
    expectMatrixNear(body->getAffinePlacement(), WrlSceneImporter::getYUpToZUp());
    // Reversed with the reflection, the faces still look outside
    EXPECT_GT(signedVolume(quads), 0.0);
    // World x in [1, 2], y in [1, 2], z in [3, 5]; in the file (x, z, -y)
    expectBounds(quads, Vector3Dd(1, 3, -2), Vector3Dd(2, 5, -1));
}

TEST(WrlSceneExporterTest, GeometryWithoutANodeIsWrittenAsPolygons)
{
    SimpleScene scene;
    addBody(&scene, new Cone(1.0, 0.5, 2.0), Matrix4x4d(), "frustum");
    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "truncated Cone"));
    EXPECT_TRUE(contains(text, "IndexedFaceSet"));

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1);
    Geometry *geometry = imported.getSimpleBodies().get(0)->getGeometry();
    ASSERT_NE(geometry, NULL);
    GeometryBounds bounds = boundsOf(geometry);
    EXPECT_NEAR(bounds.getMinimum().z(), 0.0, TOLERANCE);
    EXPECT_NEAR(bounds.getMaximum().z(), 2.0, TOLERANCE);
    EXPECT_LE(bounds.getMaximum().x(), 1.0 + TOLERANCE);
    EXPECT_GE(bounds.getMaximum().x(), 0.9);
}

TEST(WrlSceneExporterTest, NamesBecomeIdentifiers)
{
    EXPECT_TRUE(WrlSceneExporter::identifierOf("my body.1").equals("my_body_1"));
    EXPECT_TRUE(WrlSceneExporter::identifierOf("3d").equals("_3d"));
    EXPECT_TRUE(WrlSceneExporter::identifierOf("-x").equals("_-x"));
    EXPECT_TRUE(WrlSceneExporter::identifierOf("TRUE").equals("TRUE_"));
    EXPECT_TRUE(WrlSceneExporter::identifierOf("a{b}").equals("a_b_"));
    EXPECT_TRUE(WrlSceneExporter::identifierOf("").isEmpty());
}

TEST(WrlSceneExporterTest, ConfigurationWritesWorldInfoNavigationAndAxes)
{
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Matrix4x4d().translation(0, 0, 4), "ball");
    WrlExportConfiguration configuration;
    configuration.setTitle("Test world");
    ArrayList<String> types;
    types.add("EXAMINE");
    types.add("ANY");
    configuration.setNavigationTypes(types);
    configuration.setHeadlight(FALSE);
    configuration.setZUpToYUp(FALSE);
    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics, configuration);
    EXPECT_TRUE(contains(text, "title \"Test world\""));
    EXPECT_TRUE(contains(text, "headlight FALSE"));
    EXPECT_TRUE(contains(text, "\"EXAMINE\""));
    // Without the axis change, the translation stays along Z
    EXPECT_TRUE(contains(text, "translation 0 0 4"));

    configuration.setOmittingDefaults(FALSE);
    text = exportText(scene, &diagnostics, configuration);
    EXPECT_TRUE(contains(text, "scale 1 1 1"));
}

TEST(WrlSceneExporterTest, WrittenSceneReadsBackToTheSameText)
{
    SimpleScene scene;
    importFile("transforms.wrl", &scene);
    ArrayList<WrlDiagnostic> diagnostics;
    String text = exportText(scene, &diagnostics);
    WrlDocument *document = read(text, &diagnostics);
    ASSERT_NE(document, NULL);
    EXPECT_TRUE(String(write(*document, 0)).equals(text));
    delete document;
}

TEST(WrlSceneExporterTest, TestScenesSurviveARoundTrip)
{
    const char *const names[] = {
        "primitives.wrl", "transforms.wrl", "capsCombinations.wrl", "indexedFaceSets.wrl", "elevationGrid.wrl",
        "extrusion.wrl", "linesAndPoints.wrl", "earthPixel.wrl", NULL
    };
    for ( int n = 0; names[n] != NULL; n++ ) {
        SimpleScene original;
        importFile(names[n], &original);
        ArrayList<WrlDiagnostic> diagnostics;
        String text = exportText(original, &diagnostics);
        SimpleScene imported;
        ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
        const ArrayList<SimpleBody *> &a = original.getSimpleBodies();
        const ArrayList<SimpleBody *> &b = imported.getSimpleBodies();
        ASSERT_EQ(a.size(), b.size());
        for ( long i = 0; i < a.size(); i++ ) {
            Geometry *before = a.get(i)->getGeometry();
            Geometry *after = b.get(i)->getGeometry();
            EXPECT_EQ(typeid(*before), typeid(*after));
            expectMatrixNear(b.get(i)->getAffinePlacement(), a.get(i)->getAffinePlacement());
            GeometryBounds boundsBefore = boundsOf(before);
            GeometryBounds boundsAfter = boundsOf(after);
            expectNear(boundsAfter.getMinimum(), boundsBefore.getMinimum());
            expectNear(boundsAfter.getMaximum(), boundsBefore.getMaximum());
        }
        EXPECT_EQ(original.getLights().size(), imported.getLights().size());
        EXPECT_EQ(original.getCameras().size(), imported.getCameras().size());
    }
}

VITRAL_TEST_MAIN()
