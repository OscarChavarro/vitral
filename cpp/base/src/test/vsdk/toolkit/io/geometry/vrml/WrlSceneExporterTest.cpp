#include <cmath>
#include <string>
#include <typeinfo>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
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
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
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

std::string
write(const WrlDocument &document, int significantDigits)
{
    java::ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target, significantDigits));
    delete target;
    return std::string(reinterpret_cast<const char *>(output.toByteArray()), output.size());
}

/// The scene as VRML text; the losses go to the diagnostics
std::string
exportText(const SimpleScene &scene, java::ArrayList<WrlDiagnostic> *diagnostics,
    const WrlExportConfiguration &configuration = WrlExportConfiguration())
{
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnostics);
    std::string text = write(*document, configuration.getSignificantDigits());
    delete document;
    return text;
}

WrlDocument *
read(const std::string &text, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    EXPECT_NE(document, nullptr) << diagnosticsText(*diagnostics);
    return document;
}

java::ArrayList<WrlDiagnostic>
importText(const std::string &text, SimpleScene *scene)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = read(text, &diagnostics);
    if ( document != nullptr ) {
        WrlSceneImporter::importScene(*document, java::String(), nullptr, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

java::ArrayList<WrlDiagnostic>
importFile(const char *name, SimpleScene *scene)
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
    if ( document != nullptr ) {
        WrlSceneImporter::importScene(*document, url.c_str(), nullptr, scene, &diagnostics);
        delete document;
    }
    return diagnostics;
}

bool
contains(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

int
occurrences(const std::string &text, const char *part)
{
    int count = 0;
    for ( size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1) ) {
        count++;
    }
    return count;
}

bool
reported(const java::ArrayList<WrlDiagnostic> &diagnostics, const char *part)
{
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        if ( contains(diagnostics.get(i).getMessage().c_str(), part) ) {
            return true;
        }
    }
    return false;
}

void
expectNear(const Vector3Dd &a, const Vector3Dd &b, double tolerance = TOLERANCE)
{
    EXPECT_NEAR(a.x(), b.x(), tolerance);
    EXPECT_NEAR(a.y(), b.y(), tolerance);
    EXPECT_NEAR(a.z(), b.z(), tolerance);
}

void
expectColorNear(const ColorRgb &a, const ColorRgb &b)
{
    EXPECT_NEAR(a.r(), b.r(), TOLERANCE);
    EXPECT_NEAR(a.g(), b.g(), TOLERANCE);
    EXPECT_NEAR(a.b(), b.b(), TOLERANCE);
}

void
expectMatrixNear(const Matrix4x4d &a, const Matrix4x4d &b, double tolerance = TOLERANCE)
{
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            EXPECT_NEAR(a.get(row, column), b.get(row, column), tolerance) << row << ", " << column;
        }
    }
}

Matrix4x4d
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
Matrix4x4d
placementOf(int index)
{
    return Matrix4x4d().translation(index, 2.0 - index, 0.5 * index)
        .multiply(Matrix4x4d().axisRotation(0.3 + 0.2 * index, Vector3Dd(1, 2, 3).normalized()))
        .multiply(Matrix4x4d().scale(1.0 + 0.1 * index, 2.0, 0.5))
        .multiply(Matrix4x4d().axisRotation(0.4, Vector3Dd(0, 1, 1).normalized()));
}

SimpleMaterial *
materialOf(int index)
{
    ColorRgb diffuse(0.8, 0.1 * index, 0.3);
    return new SimpleMaterial(SimpleMaterial()
        .withName(java::String("paint") + java::String::valueOf(index))
        .withAmbient(ColorRgb(0.25 * diffuse.r(), 0.25 * diffuse.g(), 0.25 * diffuse.b()))
        .withDiffuse(diffuse)
        .withSpecular(ColorRgb(0.5, 0.5, 0.5))
        .withEmission(ColorRgb(0.0, 0.05, 0.0))
        .withPhongExponent(32.0)
        .withOpacity(0.75));
}

SimpleBody *
addBody(SimpleScene *scene, Geometry *geometry, const Matrix4x4d &placement, const char *name)
{
    SimpleBody *body = new SimpleBody();
    body->setGeometry(geometry);
    EXPECT_EQ(body->setAffinePlacement(placement, affineInverse(placement)), AffinePlacementStatus::Valid);
    body->setName(name);
    scene->addBody(body);
    return body;
}

java::ArrayList<Vector3Dd>
vectors(const double *values, int count)
{
    java::ArrayList<Vector3Dd> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(Vector3Dd(values[3 * i], values[3 * i + 1], values[3 * i + 2]));
    }
    return list;
}

java::ArrayList<int>
indexes(std::initializer_list<int> values)
{
    java::ArrayList<int> list;
    for ( int value : values ) {
        list.add(value);
    }
    return list;
}

TriangleMesh *
tetrahedron()
{
    const double points[] = { 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1 };
    const int triangles[] = { 0, 2, 1, 0, 1, 3, 0, 3, 2, 1, 2, 3 };
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(4);
    for ( int i = 0; i < 12; i++ ) {
        mesh->getVertexPositions().set(i, points[i]);
    }
    mesh->initTriangleArrays(4);
    for ( int i = 0; i < 12; i++ ) {
        mesh->getTriangleIndexes().set(i, triangles[i]);
    }
    mesh->calculateNormals();
    return mesh;
}

QuadMesh *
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
PolygonMesh *
polygons()
{
    const double points[] = { 0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0, 1, 1, 1 };
    java::ArrayList<java::ArrayList<int> > faces;
    faces.add(indexes({ 0, 1, 2, 3, 4 }));
    faces.add(indexes({ 1, 5, 2 }));
    java::ArrayList<ColorRgb> colors;
    for ( int i = 0; i < 6; i++ ) {
        colors.add(ColorRgb(0.1 * i, 0.5, 1.0 - 0.1 * i));
    }
    return new PolygonMesh(vectors(points, 6), faces, java::ArrayList<Vector3Dd>(), colors,
        java::ArrayList<Vector2Dd>(), false, false, 0.0);
}

ElevationGridSurface *
grid()
{
    java::ArrayList<double> heights;
    const double values[] = { 0, 0.5, 1, 0.25, 0.75, 0 };
    for ( double value : values ) {
        heights.add(value);
    }
    return new ElevationGridSurface(3, 2, 0.5, 0.25, heights);
}

ExtrusionSurface *
extrusion()
{
    java::ArrayList<Vector2Dd> section;
    section.add(Vector2Dd(1, 1));
    section.add(Vector2Dd(1, -1));
    section.add(Vector2Dd(-1, -1));
    section.add(Vector2Dd(-1, 1));
    section.add(Vector2Dd(1, 1));
    const double spine[] = { 0, 0, 0, 0, 1, 0, 1, 2, 0 };
    java::ArrayList<Vector2Dd> scales;
    scales.add(Vector2Dd(1, 1));
    scales.add(Vector2Dd(0.5, 0.5));
    scales.add(Vector2Dd(0.25, 0.5));
    java::ArrayList<Vector3Dd> axes;
    axes.add(Vector3Dd(0, 1, 0));
    java::ArrayList<double> angles;
    angles.add(0.3);
    return new ExtrusionSurface(section, vectors(spine, 3), scales, axes, angles, true, false, true, true, false, 0.0);
}

PolylineSet *
lines()
{
    const double points[] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1 };
    java::ArrayList<java::ArrayList<int> > polylines;
    polylines.add(indexes({ 0, 1, 2 }));
    polylines.add(indexes({ 2, 3 }));
    java::ArrayList<ColorRgb> colors;
    colors.add(ColorRgb(1, 0, 0));
    colors.add(ColorRgb(0, 0, 1));
    return new PolylineSet(vectors(points, 4), polylines, colors, false, 0.01);
}

PointCloud *
cloud()
{
    const double points[] = { 0, 0, 0, 1, 2, 3, -1, 0.5, 2 };
    java::ArrayList<ColorRgb> colors;
    colors.add(ColorRgb(1, 0, 0));
    colors.add(ColorRgb(0, 1, 0));
    colors.add(ColorRgb(0, 0, 1));
    return new PointCloud(vectors(points, 3), colors, 0.02);
}

void
expectSameMesh(const java::ArrayList<double> &a, const java::ArrayList<double> &b)
{
    ASSERT_EQ(a.size(), b.size());
    for ( long i = 0; i < a.size(); i++ ) {
        EXPECT_NEAR(a.get(i), b.get(i), TOLERANCE) << i;
    }
}

/// The bounds of a geometry; those of a QuadMesh, which does not give them, from its points
GeometryBounds
boundsOf(Geometry *geometry)
{
    GeometryBounds bounds;
    geometry->getBounds(bounds);
    QuadMesh *quads = dynamic_cast<QuadMesh *>(geometry);
    if ( bounds.getKind() == GeometryBounds::Kind::Unsupported && quads != nullptr ) {
        const java::ArrayList<double> &p = quads->getVertexPositions();
        Vector3Dd minimum(p.get(0), p.get(1), p.get(2));
        Vector3Dd maximum = minimum;
        for ( long i = 3; i + 2 < p.size(); i += 3 ) {
            minimum = Vector3Dd(std::fmin(minimum.x(), p.get(i)), std::fmin(minimum.y(), p.get(i + 1)),
                std::fmin(minimum.z(), p.get(i + 2)));
            maximum = Vector3Dd(std::fmax(maximum.x(), p.get(i)), std::fmax(maximum.y(), p.get(i + 1)),
                std::fmax(maximum.z(), p.get(i + 2)));
        }
        bounds.setFinite(minimum, maximum);
    }
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    return bounds;
}

void
expectBounds(Geometry *geometry, const Vector3Dd &minimum, const Vector3Dd &maximum, double tolerance = TOLERANCE)
{
    GeometryBounds bounds = boundsOf(geometry);
    expectNear(bounds.getMinimum(), minimum, tolerance);
    expectNear(bounds.getMaximum(), maximum, tolerance);
}

/// Six times the volume that the quads enclose: positive when they face outside
double
signedVolume(QuadMesh *mesh)
{
    const java::ArrayList<double> &p = mesh->getVertexPositions();
    const java::ArrayList<int> &q = mesh->getQuadIndices();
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

/// Where the body places a point of its geometry
Vector3Dd
placed(const SimpleBody *body, const Vector3Dd &local)
{
    return body->getAffinePlacement().multiply(local);
}

} // namespace

TEST(WrlSceneExporterTest, EveryGeometryClassSurvivesARoundTrip)
{
    SimpleScene scene;
    Geometry *geometries[] = {
        new Sphere(1.5), new Box(Vector3Dd(-1, 0, 2), Vector3Dd(1, 3, 5)), new Cone(1, 1, 2, true, false, true),
        new Cone(1.5, 0, 3, true, true, false), tetrahedron(), cube(), polygons(), grid(), extrusion(), lines(),
        cloud()
    };
    const int count = sizeof(geometries) / sizeof(geometries[0]);
    for ( int i = 0; i < count; i++ ) {
        SimpleBody *body = addBody(&scene, geometries[i], placementOf(i),
            (std::string("body") + std::to_string(i)).c_str());
        body->setMaterial(materialOf(i));
    }
    java::ArrayList<WrlDiagnostic> exportDiagnostics;
    std::string text = exportText(scene, &exportDiagnostics);
    EXPECT_EQ(exportDiagnostics.size(), 0) << diagnosticsText(exportDiagnostics);

    SimpleScene imported;
    java::ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
    EXPECT_EQ(importDiagnostics.size(), 0) << diagnosticsText(importDiagnostics) << text;
    const java::ArrayList<SimpleBody *> &bodies = imported.getSimpleBodies();
    ASSERT_EQ(bodies.size(), count) << text;

    for ( int i = 0; i < count; i++ ) {
        SimpleBody *body = bodies.get(i);
        EXPECT_TRUE(body->getName().equals(scene.getSimpleBodies().get(i)->getName())) << i;
        if ( i != 1 ) {
            // The Box is centred again, so its placement changes (checked below)
            expectMatrixNear(body->getAffinePlacement(), placementOf(i));
        }
        const SimpleMaterial *original = scene.getSimpleBodies().get(i)->getMaterial();
        const SimpleMaterial *material = body->getMaterial();
        ASSERT_NE(material, nullptr);
        EXPECT_TRUE(material->getName().equals(original->getName())) << i;
        expectColorNear(material->getEmission(), original->getEmission());
        EXPECT_NEAR(material->getOpacity(), original->getOpacity(), TOLERANCE);
        if ( i < 9 ) {
            expectColorNear(material->getAmbient(), original->getAmbient());
            expectColorNear(material->getDiffuse(), original->getDiffuse());
            expectColorNear(material->getSpecular(), original->getSpecular());
            EXPECT_NEAR(material->getPhongExponent(), original->getPhongExponent(), TOLERANCE);
        }
    }

    Sphere *sphere = dynamic_cast<Sphere *>(bodies.get(0)->getGeometry());
    ASSERT_NE(sphere, nullptr);
    EXPECT_NEAR(sphere->getRadius(), 1.5, TOLERANCE);

    Box *box = dynamic_cast<Box *>(bodies.get(1)->getGeometry());
    ASSERT_NE(box, nullptr);
    expectNear(box->getSize(), Vector3Dd(2, 3, 3));
    expectNear(bodies.get(1)->getAffinePlacement().multiply(box->getCenter()),
        placementOf(1).multiply(Vector3Dd(0, 1.5, 3.5)));

    Cone *cylinder = dynamic_cast<Cone *>(bodies.get(2)->getGeometry());
    ASSERT_NE(cylinder, nullptr);
    EXPECT_NEAR(cylinder->getTopRadius(), 1.0, TOLERANCE);
    EXPECT_NEAR(cylinder->getHeight(), 2.0, TOLERANCE);
    EXPECT_TRUE(cylinder->hasSide());
    EXPECT_FALSE(cylinder->hasBottom());
    EXPECT_TRUE(cylinder->hasTop());

    Cone *cone = dynamic_cast<Cone *>(bodies.get(3)->getGeometry());
    ASSERT_NE(cone, nullptr);
    EXPECT_NEAR(cone->getBottomRadius(), 1.5, TOLERANCE);
    EXPECT_EQ(cone->getTopRadius(), 0.0);
    EXPECT_TRUE(cone->hasBottom());

    TriangleMesh *triangles = dynamic_cast<TriangleMesh *>(bodies.get(4)->getGeometry());
    ASSERT_NE(triangles, nullptr);
    TriangleMesh *reference = tetrahedron();
    expectSameMesh(triangles->getVertexPositions(), reference->getVertexPositions());
    delete reference;
    EXPECT_EQ(triangles->getNumTriangles(), 4);
    EXPECT_EQ(triangles->getVertexNormals().size(), 12);

    QuadMesh *quads = dynamic_cast<QuadMesh *>(bodies.get(5)->getGeometry());
    ASSERT_NE(quads, nullptr);
    EXPECT_EQ(quads->getNumQuads(), 6);
    EXPECT_GT(signedVolume(quads), 0.0);

    PolygonMesh *mesh = dynamic_cast<PolygonMesh *>(bodies.get(6)->getGeometry());
    ASSERT_NE(mesh, nullptr);
    ASSERT_EQ(mesh->getFaceCount(), 2);
    EXPECT_EQ(mesh->getFace(0).size(), 5);
    EXPECT_FALSE(mesh->isConvex());
    EXPECT_FALSE(mesh->isSolid());
    ASSERT_TRUE(mesh->hasColors());
    expectColorNear(mesh->getColor(5), ColorRgb(0.5, 0.5, 0.5));

    ElevationGridSurface *elevation = dynamic_cast<ElevationGridSurface *>(bodies.get(7)->getGeometry());
    ASSERT_NE(elevation, nullptr);
    EXPECT_EQ(elevation->getXDimension(), 3);
    EXPECT_EQ(elevation->getZDimension(), 2);
    EXPECT_EQ(elevation->getZSpacing(), 0.25);
    EXPECT_EQ(elevation->getHeight(1, 1), 0.75);

    ExtrusionSurface *swept = dynamic_cast<ExtrusionSurface *>(bodies.get(8)->getGeometry());
    ASSERT_NE(swept, nullptr);
    EXPECT_EQ(swept->getSpine().size(), 3);
    EXPECT_EQ(swept->getScales().size(), 3);
    EXPECT_EQ(swept->getOrientationAngles().get(0), 0.3);
    EXPECT_TRUE(swept->hasBeginCap());
    EXPECT_FALSE(swept->hasEndCap());
    EXPECT_FALSE(swept->isSolid());

    PolylineSet *polylines = dynamic_cast<PolylineSet *>(bodies.get(9)->getGeometry());
    ASSERT_NE(polylines, nullptr);
    EXPECT_EQ(polylines->getPoints().size(), 4);
    EXPECT_EQ(polylines->getPolylines().size(), 2);
    EXPECT_FALSE(polylines->isColorPerVertex());
    expectColorNear(polylines->getColors().get(1), ColorRgb(0, 0, 1));

    PointCloud *points = dynamic_cast<PointCloud *>(bodies.get(10)->getGeometry());
    ASSERT_NE(points, nullptr);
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
    image->putPixel(0, 0, static_cast<char>(255), 0, 0);
    image->putPixel(1, 0, 0, static_cast<char>(200), 0);
    image->putPixel(0, 1, 0, 0, static_cast<char>(100));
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

    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_EQ(occurrences(text, "USE"), 3) << text;
    EXPECT_EQ(occurrences(text, "PixelTexture"), 1) << text;
    // SFImage starts at the lower left: the last row of the VITRAL image
    ASSERT_NE(text.find("0x000064"), std::string::npos) << text;
    EXPECT_LT(text.find("0x000064"), text.find("0xFF0000")) << text;

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 2);
    SimpleBody *a = imported.getSimpleBodies().get(0);
    SimpleBody *b = imported.getSimpleBodies().get(1);
    EXPECT_EQ(a->getGeometry(), b->getGeometry());
    EXPECT_EQ(a->getTexture(), b->getTexture());
    ASSERT_NE(a->getTexture(), nullptr);
    RGBPixel pixel;
    a->getTexture()->getPixelRgb(1, 0, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getG()), 200);
    a->getTexture()->getPixelRgb(1, 1, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getB()), 30);
    expectMatrixNear(b->getAffinePlacement(), placementOf(2));
}

TEST(WrlSceneExporterTest, LightsCamerasAndBackgroundSurviveARoundTrip)
{
    SimpleScene scene;
    PointLight *point = new PointLight(Vector3Dd(1, 2, 3), ColorRgb(0.5, 0.25, 1.0));
    point->setName("lamp");
    scene.addLight(point);
    SpotLight *spot = new SpotLight(Vector3Dd(0, 0, 5), Vector3Dd(1, 0, 4), ColorRgb(0.2, 0.2, 0.2), 0.0,
        std::cos(0.3), std::cos(0.5));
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

    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "intensity above 1")) << diagnosticsText(diagnostics);

    SimpleScene imported;
    java::ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
    EXPECT_EQ(importDiagnostics.size(), 0) << diagnosticsText(importDiagnostics);
    ASSERT_EQ(imported.getLights().size(), 3);

    const PointLight *lamp = dynamic_cast<const PointLight *>(imported.getLights().get(0));
    ASSERT_NE(lamp, nullptr);
    EXPECT_TRUE(lamp->getName().equals("lamp"));
    expectNear(lamp->getPosition(), Vector3Dd(1, 2, 3));
    expectColorNear(lamp->getEmission(), ColorRgb(0.5, 0.25, 1.0));

    const SpotLight *beam = dynamic_cast<const SpotLight *>(imported.getLights().get(1));
    ASSERT_NE(beam, nullptr);
    expectNear(beam->getPosition(), Vector3Dd(0, 0, 5));
    expectNear(beam->getPointsAt().subtract(beam->getPosition()).normalized(), Vector3Dd(1, 0, -1).normalized());
    EXPECT_NEAR(beam->getRadius(), std::cos(0.3), TOLERANCE);
    EXPECT_NEAR(beam->getFalloff(), std::cos(0.5), TOLERANCE);

    const DirectionalLight *sun = dynamic_cast<const DirectionalLight *>(imported.getLights().get(2));
    ASSERT_NE(sun, nullptr);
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

    ASSERT_NE(imported.getActiveBackground(), nullptr);
    ColorRgb sky = imported.getActiveBackground()->colorInDireccion(Vector3Dd(0, 0, 1));
    expectColorNear(sky, ColorRgb(0.1, 0.2, 0.3));
}

TEST(WrlSceneExporterTest, PlacementWithAReflectionIsWrittenAlreadyPlaced)
{
    SimpleScene scene;
    Matrix4x4d mirror = Matrix4x4d().translation(1, 2, 3).multiply(Matrix4x4d().scale(1, -1, 2));
    addBody(&scene, new Box(Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1)), mirror, "mirrored");
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "reflection")) << diagnosticsText(diagnostics);

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1);
    SimpleBody *body = imported.getSimpleBodies().get(0);
    QuadMesh *quads = dynamic_cast<QuadMesh *>(body->getGeometry());
    ASSERT_NE(quads, nullptr) << text;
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
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "truncated Cone")) << diagnosticsText(diagnostics);
    EXPECT_TRUE(contains(text, "IndexedFaceSet"));

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1);
    Geometry *geometry = imported.getSimpleBodies().get(0)->getGeometry();
    ASSERT_NE(geometry, nullptr);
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
    java::ArrayList<java::String> types;
    types.add("EXAMINE");
    types.add("ANY");
    configuration.setNavigationTypes(types);
    configuration.setHeadlight(false);
    configuration.setZUpToYUp(false);
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics, configuration);
    EXPECT_TRUE(contains(text, "title \"Test world\"")) << text;
    EXPECT_TRUE(contains(text, "headlight FALSE")) << text;
    EXPECT_TRUE(contains(text, "\"EXAMINE\"")) << text;
    // Without the axis change, the translation stays along Z
    EXPECT_TRUE(contains(text, "translation 0 0 4")) << text;

    configuration.setOmittingDefaults(false);
    text = exportText(scene, &diagnostics, configuration);
    EXPECT_TRUE(contains(text, "scale 1 1 1")) << text;
}

TEST(WrlSceneExporterTest, WrittenSceneReadsBackToTheSameText)
{
    SimpleScene scene;
    importFile("transforms.wrl", &scene);
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    WrlDocument *document = read(text, &diagnostics);
    ASSERT_NE(document, nullptr);
    EXPECT_EQ(write(*document, 0), text);
    delete document;
}

TEST(WrlSceneExporterTest, TestScenesSurviveARoundTrip)
{
    const char *const names[] = {
        "primitives.wrl", "transforms.wrl", "capsCombinations.wrl", "indexedFaceSets.wrl", "elevationGrid.wrl",
        "extrusion.wrl", "linesAndPoints.wrl", "earthPixel.wrl", nullptr
    };
    for ( int n = 0; names[n] != nullptr; n++ ) {
        SimpleScene original;
        importFile(names[n], &original);
        java::ArrayList<WrlDiagnostic> diagnostics;
        std::string text = exportText(original, &diagnostics);
        SimpleScene imported;
        java::ArrayList<WrlDiagnostic> importDiagnostics = importText(text, &imported);
        const java::ArrayList<SimpleBody *> &a = original.getSimpleBodies();
        const java::ArrayList<SimpleBody *> &b = imported.getSimpleBodies();
        ASSERT_EQ(a.size(), b.size()) << names[n] << "\n" << diagnosticsText(diagnostics) << text;
        for ( long i = 0; i < a.size(); i++ ) {
            Geometry *before = a.get(i)->getGeometry();
            Geometry *after = b.get(i)->getGeometry();
            EXPECT_EQ(typeid(*before), typeid(*after)) << names[n] << " body " << i;
            expectMatrixNear(b.get(i)->getAffinePlacement(), a.get(i)->getAffinePlacement());
            GeometryBounds boundsBefore = boundsOf(before);
            GeometryBounds boundsAfter = boundsOf(after);
            expectNear(boundsAfter.getMinimum(), boundsBefore.getMinimum());
            expectNear(boundsAfter.getMaximum(), boundsBefore.getMaximum());
        }
        EXPECT_EQ(original.getLights().size(), imported.getLights().size()) << names[n];
        EXPECT_EQ(original.getCameras().size(), imported.getCameras().size()) << names[n];
    }
}

TEST(WrlSceneExporterTest, EveryKindOfGeometryIsWrittenPlacedUnderAReflection)
{
    // The world bounds of each geometry after y -> -y
    struct { const char *name; Geometry *geometry; Vector3Dd minimum; Vector3Dd maximum; } cases[] = {
        { "triangles", tetrahedron(), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 1) },
        { "quads", cube(), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 1) },
        { "polygons", polygons(), Vector3Dd(-1, -2, 0), Vector3Dd(3, 0, 1) },
        { "grid", grid(), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0.25) }
    };
    for ( auto &each : cases ) {
        SCOPED_TRACE(each.name);
        SimpleScene scene;
        addBody(&scene, each.geometry, Matrix4x4d().scale(1, -1, 1), each.name);
        java::ArrayList<WrlDiagnostic> diagnostics;
        std::string text = exportText(scene, &diagnostics);
        EXPECT_TRUE(reported(diagnostics, "reflection")) << diagnosticsText(diagnostics);
        SimpleScene imported;
        importText(text, &imported);
        ASSERT_EQ(imported.getSimpleBodies().size(), 1) << text;
        // World (x, y, z) is (x, z, -y) in the file
        expectBounds(imported.getSimpleBodies().get(0)->getGeometry(),
            Vector3Dd(each.minimum.x(), each.minimum.z(), -each.maximum.y()),
            Vector3Dd(each.maximum.x(), each.maximum.z(), -each.minimum.y()));
    }
}

TEST(WrlSceneExporterTest, LinesAndPointsUnderAReflectionKeepTheirColors)
{
    SimpleScene scene;
    Matrix4x4d mirror = Matrix4x4d().scale(1, -1, 1);
    addBody(&scene, lines(), mirror, "lines");
    addBody(&scene, cloud(), mirror, "points");
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 2) << text;
    PolylineSet *polylines = dynamic_cast<PolylineSet *>(imported.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(polylines, nullptr);
    expectNear(placed(imported.getSimpleBodies().get(0), polylines->getPoints().get(3)), Vector3Dd(0, -1, 1));
    EXPECT_EQ(polylines->getPolylines().size(), 2);
    expectColorNear(polylines->getColors().get(1), ColorRgb(0, 0, 1));
    PointCloud *points = dynamic_cast<PointCloud *>(imported.getSimpleBodies().get(1)->getGeometry());
    ASSERT_NE(points, nullptr);
    expectNear(placed(imported.getSimpleBodies().get(1), points->getPoints().get(1)), Vector3Dd(1, -2, 3));
    expectColorNear(points->getColors().get(1), ColorRgb(0, 1, 0));
}

TEST(WrlSceneExporterTest, PolygonsKeepTheirNormalsAndTextureCoordinates)
{
    const double points[] = { 0, 0, 0, 2, 0, 0, 3, 1, 0, 1, 2, 0, -1, 1, 0 };
    const double directions[] = { 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, -1, -1, 0, 0 };
    java::ArrayList<java::ArrayList<int> > faces;
    faces.add(indexes({ 0, 1, 2, 3, 4 }));
    java::ArrayList<Vector2Dd> uvs;
    for ( int i = 0; i < 5; i++ ) {
        uvs.add(Vector2Dd(0.25 * i, 1.0 - 0.25 * i));
    }
    SimpleScene scene;
    addBody(&scene, new PolygonMesh(vectors(points, 5), faces, vectors(directions, 5), java::ArrayList<ColorRgb>(),
        uvs, true, true, 0.0), Matrix4x4d(), "pentagon");
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1) << text;
    PolygonMesh *mesh = dynamic_cast<PolygonMesh *>(imported.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr) << text;
    ASSERT_TRUE(mesh->hasNormals());
    ASSERT_TRUE(mesh->hasUvs());
    EXPECT_FALSE(mesh->hasColors());
    for ( int i = 0; i < 5; i++ ) {
        expectNear(mesh->getNormal(i), Vector3Dd(directions[3 * i], directions[3 * i + 1], directions[3 * i + 2]));
        EXPECT_NEAR(mesh->getUv(i).x(), 0.25 * i, TOLERANCE);
        EXPECT_NEAR(mesh->getUv(i).y(), 1.0 - 0.25 * i, TOLERANCE);
    }
}

TEST(WrlSceneExporterTest, FacesWithHolesAreTriangulated)
{
    // A cube of side 3 with a square tunnel of side 1 through its top and bottom faces
    Box block(Vector3Dd(0, 0, 0), Vector3Dd(3, 3, 3));
    Box tunnel(Vector3Dd(1, 1, -1), Vector3Dd(2, 2, 4));
    PolyhedralBoundedSolid *a = block.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid *b = tunnel.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid *solid =
        PolyhedralBoundedSolidModeler::setOp(a, b, PolyhedralBoundedSolidModeler::SUBTRACT);
    delete a;
    delete b;
    SimpleScene scene;
    addBody(&scene, solid, Matrix4x4d(), "holed");
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1) << text;
    PolygonMesh *mesh = dynamic_cast<PolygonMesh *>(imported.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr) << text;
    // Six times the enclosed volume, 27 - 3, positive since the faces look outside
    double volume = 0;
    for ( int f = 0; f < mesh->getFaceCount(); f++ ) {
        java::ArrayList<int> face = mesh->getFace(f);
        for ( long k = 1; k + 1 < face.size(); k++ ) {
            volume += mesh->getPosition(face.get(0)).dotProduct(
                mesh->getPosition(face.get(k)).crossProduct(mesh->getPosition(face.get(k + 1))));
        }
    }
    EXPECT_NEAR(volume, 6.0 * 24.0, 1e-6);
}

TEST(WrlSceneExporterTest, MaterialValuesOutsideVrmlAreReported)
{
    SimpleScene scene;
    addBody(&scene, new Sphere(1.0), Matrix4x4d(), "ball")->setMaterial(new SimpleMaterial(SimpleMaterial()
        .withName("paint")
        .withAmbient(ColorRgb(1.0, 0.9, 0.8))
        .withDiffuse(ColorRgb(0.5, 0.5, 0.5))
        .withPhongExponent(200.0)
        .withReflectionCoefficient(0.1)));
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(contains(text, "ambientIntensity 1\n")) << text;
    EXPECT_TRUE(contains(text, "shininess 1\n")) << text;
    ASSERT_EQ(diagnostics.size(), 4) << diagnosticsText(diagnostics);
    EXPECT_TRUE(diagnostics.get(0).getMessage().equals("material paint: the ambient color is not a multiple of the "
        "diffuse color, so ambientIntensity is their mean ratio"));
    EXPECT_TRUE(diagnostics.get(1).getMessage().equals("material paint: ambientIntensity above 1 is written as 1"));
    EXPECT_TRUE(diagnostics.get(2).getMessage().equals("material paint: a Phong exponent above 128 is written as 128"));
    EXPECT_TRUE(diagnostics.get(3).getMessage().equals(
        "material paint: reflection, refraction and transmittance are left out"));
}

TEST(WrlSceneExporterTest, WhatVrmlHasNoNodeForIsReported)
{
    SimpleScene scene;
    AmbientLight *ambient = new AmbientLight(ColorRgb(0.1, 0.1, 0.1));
    ambient->setName("everywhere");
    scene.addLight(ambient);
    PointLight *dark = new PointLight(Vector3Dd(1, 2, 3), ColorRgb(0, 0, 0));
    dark->setName("dark");
    scene.addLight(dark);
    SpotLight *spot = new SpotLight(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, 0), ColorRgb(1, 1, 1), 2.0,
        std::cos(0.3), std::cos(0.5));
    spot->setName("spot");
    scene.addLight(spot);
    Camera *plan = new Camera();
    plan->setName("plan");
    plan->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    scene.addCamera(plan);
    SimpleBody *empty = new SimpleBody();
    empty->setName("empty");
    scene.addBody(empty);
    RGBAImageUncompressed image;
    image.init(1, 1);
    scene.addBackground(new FixedBackground(plan, &image));
    scene.setActiveBackgroundIndex(0);

    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(reported(diagnostics, "light everywhere has no VRML node and is left out"));
    EXPECT_TRUE(reported(diagnostics, "the exponent of SpotLight spot is left out"));
    EXPECT_TRUE(reported(diagnostics,
        "VRML 97 has no orthographic Viewpoint: camera plan is written as a perspective one"));
    EXPECT_TRUE(reported(diagnostics, "body empty has no geometry and is left out"));
    EXPECT_TRUE(reported(diagnostics, "only a SimpleBackground is written: the active background is left out"));
    EXPECT_EQ(diagnostics.size(), 5) << diagnosticsText(diagnostics);
    EXPECT_FALSE(contains(text, "Background")) << text;
    EXPECT_FALSE(contains(text, "everywhere")) << text;

    // A light without emission is a white one with intensity 0
    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getLights().size(), 2);
    expectColorNear(imported.getLights().get(0)->getEmission(), ColorRgb(0, 0, 0));
    EXPECT_TRUE(contains(text, "intensity 0\n")) << text;
}

TEST(WrlSceneExporterTest, TexturesWithAlphaSurviveARoundTrip)
{
    SimpleScene scene;
    RGBAImageUncompressed *image = new RGBAImageUncompressed();
    image->init(1, 2);
    image->putPixel(0, 0, 1, 2, 3, 4);
    image->putPixel(0, 1, static_cast<char>(250), static_cast<char>(251), static_cast<char>(252),
        static_cast<char>(253));
    scene.addImage(image);
    addBody(&scene, new Sphere(1.0), Matrix4x4d(), "ball")->setTextureReference(image);
    java::ArrayList<WrlDiagnostic> diagnostics;
    std::string text = exportText(scene, &diagnostics);
    EXPECT_TRUE(contains(text, "0xFAFBFCFD")) << text;

    SimpleScene imported;
    importText(text, &imported);
    ASSERT_EQ(imported.getSimpleBodies().size(), 1);
    RGBAImageUncompressed *read =
        dynamic_cast<RGBAImageUncompressed *>(imported.getSimpleBodies().get(0)->getTexture());
    ASSERT_NE(read, nullptr) << text;
    RGBAPixel pixel;
    read->getPixelRgba(0, 0, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getR()), 1);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getA()), 4);
    read->getPixelRgba(0, 1, &pixel);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getG()), 251);
    EXPECT_EQ(static_cast<unsigned char>(pixel.getA()), 253);
}
