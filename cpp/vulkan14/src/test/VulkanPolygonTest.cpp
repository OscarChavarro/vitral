#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

static const int FLAGS = GeometryDifference::SURFACE;

static void
addFace(java::ArrayList<java::ArrayList<int> > &faces, const int *indexes, int count)
{
    java::ArrayList<int> face;
    for (int i = 0; i < count; i++) {
        face.add(indexes[i]);
    }
    faces.add(face);
}

/** A star of 5 points and a tilted concave polygon next to it */
static PolygonMesh *
createPolygons(bool hasNormals, bool hasCoordinates)
{
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<Vector2Dd> uvs;
    int star[10];
    for (int i = 0; i < 10; i++) {
        const double angle = 0.2 + i * 3.14159265358979 / 5.0;
        const double r = i % 2 == 0 ? 1.5 : 0.6;
        positions.add(Vector3Dd(r * std::cos(angle), r * std::sin(angle), 0.3));
        star[i] = i;
    }
    const double u[6][2] = {
        {-1.0, -1.0}, {1.0, -1.0}, {1.0, 0.0}, {0.0, 0.0}, {0.0, 1.2}, {-1.0, 1.0}};
    int corner[6];
    for (int i = 0; i < 6; i++) {
        positions.add(Vector3Dd(u[i][0], 0.3 * u[i][0] + 0.5 * u[i][1], u[i][1] - 0.4));
        corner[i] = 10 + i;
    }
    for (long int i = 0; i < positions.size(); i++) {
        const Vector3Dd p = positions.get(i);
        if (hasNormals) {
            normals.add(Vector3Dd(0.4 * p.x(), 0.3 * p.y() - 0.2, 1.0).normalized());
        }
        if (hasCoordinates) {
            uvs.add(Vector2Dd(0.3 * p.x() + 0.1 * i, p.y() * p.y()));
        }
    }
    java::ArrayList<java::ArrayList<int> > faces;
    addFace(faces, star, 10);
    addFace(faces, corner, 6);
    return new PolygonMesh(
        positions, faces, normals, java::ArrayList<ColorRgb>(), uvs, false, false, 0.0);
}

TEST(VulkanPolygonTest, PolygonMeshes)
{
    GeometryDifference::check("Polygon mesh", createPolygons(false, false), FLAGS);
    GeometryDifference::check("Polygon mesh with attributes", createPolygons(true, true), FLAGS);
    GeometryDifference::check("Polygon mesh with coordinates", createPolygons(false, true), FLAGS);
}

static ElevationGridSurface *
createGrid(bool hasNormals, bool normalPerVertex, bool ccw)
{
    const int columns = 9;
    const int rows = 7;
    java::ArrayList<double> heights;
    java::ArrayList<Vector3Dd> normals;
    for (int j = 0; j < rows; j++) {
        for (int i = 0; i < columns; i++) {
            heights.add(0.3 * std::sin(1.1 * i) * std::cos(0.9 * j));
        }
    }
    const int count = normalPerVertex ? rows * columns : (rows - 1) * (columns - 1);
    for (int i = 0; hasNormals && i < count; i++) {
        normals.add(Vector3Dd(0.4 * std::sin(0.7 * i), 1.0, 0.4 * std::cos(1.3 * i)).normalized());
    }
    return new ElevationGridSurface(columns, rows, 0.3, 0.4, heights, normals,
        normalPerVertex, java::ArrayList<ColorRgb>(), true, java::ArrayList<Vector2Dd>(), ccw, true,
        0.0);
}

TEST(VulkanPolygonTest, ElevationGrids)
{
    GeometryDifference::check("Elevation grid", createGrid(false, true, true), FLAGS);
    GeometryDifference::check("Elevation grid, clockwise", createGrid(false, true, false), FLAGS);
    GeometryDifference::check("Elevation grid, smooth", createGrid(true, true, true), FLAGS);
    GeometryDifference::check(
        "Elevation grid, normal per cell", createGrid(true, false, true), FLAGS);
}

static ExtrusionSurface *
createExtrusion(bool isClosed, bool hasCaps)
{
    // A cross section with the shape of an L
    const double section[7][2] = {
        {0.4, 0.4}, {0.4, -0.4}, {-0.4, -0.4}, {-0.4, 0.0}, {0.0, 0.0}, {0.0, 0.4}, {0.4, 0.4}};
    java::ArrayList<Vector2Dd> crossSection;
    java::ArrayList<Vector3Dd> spine;
    java::ArrayList<Vector2Dd> scales;
    java::ArrayList<Vector3Dd> axes;
    java::ArrayList<double> angles;
    for (int i = 0; i < (isClosed ? 7 : 6); i++) {
        crossSection.add(Vector2Dd(section[i][0], section[i][1]));
    }
    for (int i = 0; i < 6; i++) {
        spine.add(Vector3Dd(0.8 * std::sin(0.5 * i), 0.4 * i - 1.0, 0.1 * i * i));
        scales.add(Vector2Dd(1.0 + 0.1 * i, 1.2 - 0.1 * i));
        axes.add(Vector3Dd(0.0, 1.0, 0.0));
        angles.add(0.15 * i);
    }
    return new ExtrusionSurface(
        crossSection, spine, scales, axes, angles, hasCaps, hasCaps, true, false, true, 0.0);
}

TEST(VulkanPolygonTest, Extrusions)
{
    GeometryDifference::check("Extrusion", createExtrusion(true, true), FLAGS);
    GeometryDifference::check("Extrusion without caps", createExtrusion(true, false), FLAGS);
    GeometryDifference::check("Extrusion of an open section", createExtrusion(false, false), FLAGS);
}

TEST(VulkanPolygonTest, QuadMeshes)
{
    for (int smooth = 0; smooth < 2; smooth++) {
        QuadMesh *mesh = new QuadMesh();
        const int side = 6;
        mesh->initVertexPositionsArray((side + 1) * (side + 1));
        mesh->initQuadArrays(side * side);
        for (int i = 0; i <= side; i++) {
            for (int j = 0; j <= side; j++) {
                const int k = i * (side + 1) + j;
                mesh->getVertexPositions().set(3 * k, 0.4 * i - 1.2);
                mesh->getVertexPositions().set(3 * k + 1, 0.4 * j - 1.2);
                mesh->getVertexPositions().set(3 * k + 2, 0.4 * std::sin(1.3 * i + 0.8 * j));
                if (smooth != 0) {
                    mesh->getVertexUvs().add(static_cast<double>(i) / side);
                    mesh->getVertexUvs().add(static_cast<double>(j) / side);
                }
                if (i < side && j < side) {
                    mesh->setQuadAt(i * side + j, k, k + side + 1, k + side + 2, k + 1);
                }
            }
        }
        GeometryDifference::check(smooth != 0 ? "Smooth quad mesh" : "Quad mesh", mesh, FLAGS);
    }
}

TEST(VulkanPolygonTest, TriangleStrips)
{
    java::ArrayList<Vertex> vertices;
    java::ArrayList<java::ArrayList<int> > strips;
    for (int s = 0; s < 3; s++) {
        java::ArrayList<int> strip;
        for (int i = 0; i < 12; i++) {
            strip.add(static_cast<int>(vertices.size()));
            vertices.add(Vertex(Vector3Dd(0.2 * i - 1.1, 0.7 * s - 1.0 + 0.6 * (i % 2),
                0.4 * std::sin(0.9 * i + s))));
        }
        strips.add(strip);
    }
    TriangleStripMesh *mesh = new TriangleStripMesh();
    mesh->setVertexes(vertices);
    mesh->setStrips(strips);
    GeometryDifference::check("Triangle strips", mesh, FLAGS);
}

static void
addSquare(Polygon2D &polygon, double x, double y, double size)
{
    polygon.addVertex(x - size, y - size);
    polygon.addVertex(x + size, y - size);
    polygon.addVertex(x + 1.2 * size, y + size);
    polygon.addVertex(x - size, y + 0.9 * size);
}

TEST(VulkanPolygonTest, PolygonsWithHoles)
{
    for (int classified = 0; classified < 2; classified++) {
        Polygon2D *polygon = new Polygon2D();
        addSquare(*polygon, 0.0, 0.0, 1.4);
        polygon->nextLoop();
        addSquare(*polygon, 0.1, -0.1, 1.0);
        polygon->nextLoop();
        addSquare(*polygon, 0.1, 0.1, 0.4);
        polygon->nextLoop();
        addSquare(*polygon, 2.3, 0.4, 0.5);
        if (classified != 0) {
            polygon->classifyContourHoles();
        }
        GeometryDifference::check(
            classified != 0 ? "Polygon 2D with holes" : "Polygon 2D", polygon, FLAGS);
    }
}

TEST(VulkanPolygonTest, PolyhedralSolids)
{
    Box box(1.6, 1.1, 2.0);
    GeometryDifference::check("Polyhedral box", box.exportToPolyhedralBoundedSolid(), FLAGS);
    GeometryDifference::check(
        "Polyhedral APPE1967_1", SimpleTestGeometryLibrary::createTestObjectAPPE1967_1(), FLAGS);
    GeometryDifference::check(
        "Polyhedral APPE1967_2", SimpleTestGeometryLibrary::createTestObjectAPPE1967_2(), FLAGS);
    GeometryDifference::check(
        "Polyhedral APPE1967_3", SimpleTestGeometryLibrary::createTestObjectAPPE1967_3(), FLAGS);
}
