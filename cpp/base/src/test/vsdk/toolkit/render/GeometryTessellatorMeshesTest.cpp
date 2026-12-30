#include <gtest/gtest.h>

#include <cmath>
#include <map>
#include <string>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobComponent.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"

/*
C++ counterpart of Java's `GeometryTessellatorMeshesTest`: geometric
properties of the triangles of each kind of geometry (closed boundary,
enclosed volume, area, orientation of the normals and distance of the
vertices to the analytic surface).
*/
namespace {

typedef TriangleArrayBuilder::TriangleArrays TriangleArrays;

const double PI = 3.14159265358979323846;

/** The triangles of the front side of the arrays of a geometry. */
class FrontSide {
private:
    TriangleArrays* arrays;

public:
    FrontSide(Geometry* geometry, bool withTangentFrames)
        : arrays(GeometryTessellator::tessellate(geometry, withTangentFrames))
    {
    }
    ~FrontSide() { delete arrays; }
    FrontSide(const FrontSide&) = delete;
    FrontSide& operator=(const FrontSide&) = delete;

    bool isNull() const { return arrays == nullptr; }
    const TriangleArrays& get() const { return *arrays; }
    int size() const { return arrays->getFrontVertexCount(); }

    static Vector3Dd at(const java::ArrayList<float>& a, int i)
    {
        return Vector3Dd(a.get(3 * i), a.get(3 * i + 1), a.get(3 * i + 2));
    }
    Vector3Dd position(int i) const { return at(arrays->getPositions(), i); }
    Vector3Dd normal(int i) const { return at(arrays->getNormals(), i); }

    double area() const
    {
        double sum = 0;
        for ( int i = 0; i < size(); i += 3 ) {
            sum += position(i + 1).subtract(position(i))
                .crossProduct(position(i + 2).subtract(position(i))).length() / 2;
        }
        return sum;
    }

    /** The signed volume: positive when the triangles look outside. */
    double volume() const
    {
        double sum = 0;
        for ( int i = 0; i < size(); i += 3 ) {
            sum += position(i).dotProduct(position(i + 1).crossProduct(position(i + 2))) / 6;
        }
        return sum;
    }

    std::string keyAt(int i) const
    {
        const Vector3Dd p = position(i);
        return std::to_string(std::llround(p.x() * 1e4)) + "," + std::to_string(std::llround(p.y() * 1e4)) + "," +
            std::to_string(std::llround(p.z() * 1e4));
    }

    /** Each edge is used as many times in a direction as in the other. */
    bool isClosed() const
    {
        std::map<std::string, int> edges;
        for ( int i = 0; i < size(); i++ ) {
            const std::string a = keyAt(i);
            const std::string b = keyAt(i % 3 == 2 ? i - 2 : i + 1);
            if ( a != b ) {
                edges[a + ">" + b]++;
                edges[b + ">" + a]--;
            }
        }
        for ( std::map<std::string, int>::const_iterator it = edges.begin(); it != edges.end(); ++it ) {
            if ( it->second != 0 ) {
                return false;
            }
        }
        return true;
    }

    /** The normals are unit vectors at the side the triangles look to. */
    bool hasNormalsOfItsFrontSide() const
    {
        for ( int i = 0; i < size(); i += 3 ) {
            const Vector3Dd face = position(i + 1).subtract(position(i))
                .crossProduct(position(i + 2).subtract(position(i)));
            for ( int k = 0; k < 3; k++ ) {
                const Vector3Dd n = normal(i + k);
                if ( std::fabs(n.length() - 1) > 1e-5 || n.dotProduct(face) < -1e-7 ) {
                    return false;
                }
            }
        }
        return true;
    }
};

/** Area of the polygon of `SLICES` sides that approximates a unit disk. */
double unitDiskArea()
{
    const int n = GeometryTessellator::SLICES;
    return n / 2.0 * std::sin(2 * PI / n);
}

void expectClosedSolid(Geometry* geometry, double volume, double tolerance)
{
    const FrontSide side(geometry, false);
    ASSERT_FALSE(side.isNull());
    EXPECT_TRUE(side.isClosed());
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    EXPECT_NEAR(volume, side.volume(), tolerance);
}

/** The keys of two objects with the same shape and of a class keyed by identity. */
void expectIdentityKeys(Geometry* a, Geometry* b, const char* prefix)
{
    const java::String key = GeometryTessellator::meshKey(a);
    EXPECT_TRUE(key.startsWith(prefix)) << key.c_str();
    EXPECT_STREQ(key.c_str(), GeometryTessellator::meshKey(a).c_str());
    EXPECT_STRNE(key.c_str(), GeometryTessellator::meshKey(b).c_str());
}

std::string keyOf(Geometry* geometry)
{
    return GeometryTessellator::meshKey(geometry).c_str();
}

/** The control points (i/3, j/3 * (i/3)^collapse, 0). */
void initControlPoints(Vector3Dd net[4][4], bool collapsed)
{
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            net[i][j] = Vector3Dd(i / 3.0, j / 3.0 * (collapsed ? i / 3.0 : 1.0), 0);
        }
    }
}

java::ArrayList<Vertex> squareVertices(const Vector3Dd& normal)
{
    java::ArrayList<Vertex> vertices;
    vertices.add(Vertex(Vector3Dd(0, 0, 0), normal, 0.0, 0.0));
    vertices.add(Vertex(Vector3Dd(1, 0, 0), normal, 1.0, 0.0));
    vertices.add(Vertex(Vector3Dd(1, 1, 0), normal, 1.0, 0.5));
    vertices.add(Vertex(Vector3Dd(0, 1, 0), normal, 0.0, 0.5));
    return vertices;
}

java::ArrayList<Triangle> squareTriangles()
{
    java::ArrayList<Triangle> triangles;
    triangles.add(Triangle(0, 1, 2));
    triangles.add(Triangle(0, 2, 3));
    return triangles;
}

}

TEST(GeometryTessellatorMeshesTest, given_volumes_when_tessellated_then_theyAreClosedWithTheVolumeOfTheirPolygons)
{
    // 1. Arrange
    const double disk = unitDiskArea();
    Cone frustum(1, 0.5, 2);
    Cone cone(1, 0, 3);
    Arrow arrow(1.0, 0.6, 0.1, 0.2);
    Box box(2, 4, 6);
    Tube cylinder(0, 1, 2);
    Tube tube(0.5, 1, 2);
    Prism prism(4, 1, 2);
    Torus torus(2, 0.5);

    // Action / Assert
    expectClosedSolid(&frustum, disk * 2 * (1 + 0.5 + 0.25) / 3, 1e-5);
    expectClosedSolid(&cone, disk, 1e-5);
    expectClosedSolid(&arrow, disk * (0.01 + 0.04 * 0.6 / 3), 1e-6);
    expectClosedSolid(&box, 48, 1e-6);
    expectClosedSolid(&cylinder, disk * 2, 1e-5);
    expectClosedSolid(&tube, disk * 2 * (1 - 0.25), 1e-5);
    // A square of circumradius 1 has an area of 2
    expectClosedSolid(&prism, 4, 1e-5);
    // The mesh is inscribed: a bit less than 2 PI^2 R r^2
    expectClosedSolid(&torus, 2 * PI * PI * 2 * 0.25 * 0.985, 0.1);
}

TEST(GeometryTessellatorMeshesTest, given_geometriesKeyedByTheirData_when_keysComputed_then_areWrittenAsInJava)
{
    // 1. Arrange
    Box box(2, 4, 6);
    Torus torus(2, 0.5);
    Tube tube(0.5, 1, 2);
    InfinitePlane plane(0, 0, 2, -6);
    QuadricSurface sphere(Vector3Dd(1, 1, 1), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), -1);
    BlobSolid blob(0.5, false);
    blob.addComponent(BlobComponent(Vector3Dd(1, 2, 3), 1.5, 2));

    // Action / Assert
    EXPECT_EQ("box/-1.0/-2.0/-3.0/1.0/2.0/3.0", keyOf(&box));
    EXPECT_EQ("torus/2.0/0.5", keyOf(&torus));
    EXPECT_EQ("tube/0.5/1.0/2.0", keyOf(&tube));
    EXPECT_EQ("infiniteplane/0.0/0.0/2.0/-6.0", keyOf(&plane));
    EXPECT_EQ("quadric/1.0,1.0,1.0/0.0,0.0,0.0/0.0,0.0,0.0/-1.0/64", keyOf(&sphere));
    EXPECT_EQ("blob/0.5/1.0,2.0,3.0/1.5/2.0/64", keyOf(&blob));
}

TEST(GeometryTessellatorMeshesTest, given_polynomials_when_keysComputed_then_theyDependOnTheirCoefficients)
{
    // 1. Arrange
    PolynomialSurface a(2, false);
    PolynomialSurface b(2, false);
    a.getCoefficients()[0] = 1.5;
    b.getCoefficients()[0] = 1.5;

    // Action
    const std::string key = keyOf(&a);

    // Assert
    EXPECT_EQ(0U, key.find("polynomial/2/[1.5, 0.0, 0.0, "));
    EXPECT_EQ(key, keyOf(&b));
    b.getCoefficients()[1] = -1;
    EXPECT_NE(key, keyOf(&b));
}

TEST(GeometryTessellatorMeshesTest, given_geometriesKeyedByIdentity_when_keysComputed_then_eachObjectHasItsKey)
{
    // 1. Arrange
    TriangleMesh meshes[2];
    QuadMesh quads[2];
    TriangleStripMesh strips[2];
    VoxelVolume voxels[2];
    voxels[0].init(1, 1, 1);
    voxels[1].init(1, 1, 1);
    HeightFieldSolid field0(2, 2, Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    HeightFieldSolid field1(2, 2, Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1));
    Vector3Dd net[4][4];
    initControlPoints(net, false);
    SubdividedBezierPatch bezier0(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    SubdividedBezierPatch bezier1(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    ParametricBiCubicPatch patches[2];
    patches[0].buildBezierPatch(net);
    patches[1].buildBezierPatch(net);

    // Action / Assert
    expectIdentityKeys(&meshes[0], &meshes[1], "trianglemesh/");
    expectIdentityKeys(&quads[0], &quads[1], "quadmesh/");
    expectIdentityKeys(&strips[0], &strips[1], "trianglestripmesh/");
    expectIdentityKeys(&voxels[0], &voxels[1], "voxelvolume/");
    expectIdentityKeys(&field0, &field1, "tessellatedsolid/");
    expectIdentityKeys(&bezier0, &bezier1, "subdividedbezierpatch/");
    expectIdentityKeys(&patches[0], &patches[1], "parametricbicubicpatch/");

    // Action: changes of an object that change its mesh
    const std::string voxelKey = keyOf(&voxels[0]);
    const std::string patchKey = keyOf(&patches[0]);
    voxels[0].setThreshold(3);
    net[0][0] = Vector3Dd(0, 0, 1);
    patches[0].buildBezierPatch(net);

    // Assert
    EXPECT_NE(voxelKey, keyOf(&voxels[0]));
    EXPECT_NE(patchKey, keyOf(&patches[0]));
}

TEST(GeometryTessellatorMeshesTest, given_functionalSurface_when_itsBoundsChange_then_itsKeyChanges)
{
    // 1. Arrange
    FunctionalExplicitSurface surface("x*y");

    // Action
    const std::string key = keyOf(&surface);
    const std::string again = keyOf(&surface);
    surface.setBounds(0, 0, 0, 1, 1, 1);

    // Assert
    EXPECT_EQ(0U, key.find("functionalexplicitsurface/"));
    EXPECT_EQ(key, again);
    EXPECT_NE(key, keyOf(&surface));
}

TEST(GeometryTessellatorMeshesTest, given_triangleMeshWithoutNormals_when_tessellated_then_theyAreUpAndTheUvsZero)
{
    // 1. Arrange
    TriangleMesh mesh;
    TriangleMesh empty;
    mesh.setVertexes(squareVertices(Vector3Dd(0, 0, 0)), false, false, false, false);
    mesh.setTriangles(squareTriangles());

    // Action
    const FrontSide side(&mesh, true);

    // Assert
    ASSERT_FALSE(side.isNull());
    EXPECT_EQ(6, side.size());
    EXPECT_NEAR(1.0, side.area(), 1e-6);
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(1.0, side.normal(i).z());
        EXPECT_EQ(0.0f, side.get().getUvs().get(2 * i));
        EXPECT_EQ(0.0f, side.get().getUvs().get(2 * i + 1));
        // The tangent is a unit vector of the surface
        const Vector3Dd tangent = FrontSide::at(side.get().getTangents(), i);
        EXPECT_NEAR(1.0, tangent.length(), 1e-5);
        EXPECT_NEAR(0.0, tangent.z(), 1e-6);
    }
    EXPECT_TRUE(FrontSide(&empty, false).isNull());
}

TEST(GeometryTessellatorMeshesTest, given_doubleSidedTriangleMesh_when_tessellated_then_itsAttributesAreKeptAndItHasABackSide)
{
    // 1. Arrange
    const double c = std::sqrt(0.5);
    TriangleMesh mesh;
    mesh.setVertexes(squareVertices(Vector3Dd(c, 0, c)), true, false, false, true);
    mesh.setTriangles(squareTriangles());
    mesh.setDoubleSided(true);

    // Action
    const FrontSide side(&mesh, false);

    // Assert
    ASSERT_FALSE(side.isNull());
    EXPECT_EQ(6, side.size());
    EXPECT_EQ(12, side.get().getVertexCount());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(c, side.normal(i).x(), 1e-6);
        EXPECT_NEAR(c, side.normal(i).z(), 1e-6);
        EXPECT_NEAR(side.position(i).x(), side.get().getUvs().get(2 * i), 1e-6);
        EXPECT_NEAR(side.position(i).y() / 2, side.get().getUvs().get(2 * i + 1), 1e-6);
    }
}

TEST(GeometryTessellatorMeshesTest, given_quadMeshWithInvalidQuad_when_tessellated_then_theOthersHaveTheirFaceNormals)
{
    // 1. Arrange: a quad, one with an index that does not exist and a point
    java::ArrayList<Vertex> vertices = squareVertices(Vector3Dd(0, 0, 0));
    vertices.add(Vertex(Vector3Dd(1, 1, 2), Vector3Dd(0, 0, 0), 0.0, 0.0));
    vertices.add(Vertex(Vector3Dd(1, 0, 2), Vector3Dd(0, 0, 0), 0.0, 0.0));
    QuadMesh mesh;
    QuadMesh empty;
    mesh.setVertexes(vertices);
    mesh.initQuadArrays(4);
    mesh.setQuadAt(0, 0, 1, 2, 3);
    mesh.setQuadAt(1, 0, 1, 2, 9);
    mesh.setQuadAt(2, 1, 1, 1, 1);
    mesh.setQuadAt(3, 1, 2, 4, 5);

    // Action
    const FrontSide side(&mesh, false);

    // Assert
    ASSERT_FALSE(side.isNull());
    ASSERT_EQ(3 * 6, side.size());
    EXPECT_EQ(2 * 3 * 6, side.get().getVertexCount());
    EXPECT_NEAR(1.0 + 2.0, side.area(), 1e-6);
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(1.0, side.normal(i).z());
        EXPECT_EQ(1.0, side.normal(6 + i).z());
        EXPECT_EQ(1.0, side.normal(12 + i).x());
    }
    EXPECT_TRUE(FrontSide(&empty, false).isNull());
}

TEST(GeometryTessellatorMeshesTest, given_strips_when_tessellated_then_allTheirTrianglesLookToTheSameSide)
{
    // 1. Arrange: a band of 2 x 1, and a strip with its three vertices in line
    java::ArrayList<Vertex> vertices;
    for ( int i = 0; i < 3; i++ ) {
        vertices.add(Vertex(Vector3Dd(0, i, 0), Vector3Dd(0, 0, 0)));
        vertices.add(Vertex(Vector3Dd(-1, i, 0), Vector3Dd(0, 0, 0)));
    }
    java::ArrayList<int> band;
    for ( int i = 0; i < 6; i++ ) {
        band.add(i);
    }
    java::ArrayList<int> inLine;
    inLine.add(0);
    inLine.add(2);
    inLine.add(4);
    java::ArrayList<int> repeated;
    repeated.add(0);
    repeated.add(1);
    repeated.add(1);
    repeated.add(3);
    java::ArrayList< java::ArrayList<int> > strips;
    strips.add(band);
    strips.add(inLine);
    java::ArrayList< java::ArrayList<int> > degenerate;
    degenerate.add(repeated);
    TriangleStripMesh mesh;
    TriangleStripMesh nothing;
    mesh.setVertexes(vertices);
    mesh.setStrips(strips);
    nothing.setVertexes(vertices);
    nothing.setStrips(degenerate);

    // Action
    const FrontSide side(&mesh, false);

    // Assert
    ASSERT_FALSE(side.isNull());
    ASSERT_EQ(4 * 3, side.size());
    EXPECT_EQ(2 * 4 * 3, side.get().getVertexCount());
    EXPECT_NEAR(2.0, side.area(), 1e-6);
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    for ( int i = 1; i < side.size(); i++ ) {
        EXPECT_NEAR(1.0, side.normal(0).dotProduct(side.normal(i)), 1e-6);
    }
    EXPECT_TRUE(FrontSide(&nothing, false).isNull());
}

TEST(GeometryTessellatorMeshesTest, given_functionalSurface_when_tessellated_then_itsVerticesAreOnTheFunction)
{
    // 1. Arrange: a hyperbolic paraboloid, and one clamped to a slab
    FunctionalExplicitSurface surface("x*y");
    surface.setBounds(-1, 0, -2, 3, 2, 8);
    FunctionalExplicitSurface clamped("x*y");
    clamped.setBounds(1, 1, 0, 2, 2, 0.5);

    // Action
    const FrontSide side(&surface, false);
    const FrontSide flat(&clamped, false);

    // Assert: 10 x 10 cells
    ASSERT_FALSE(side.isNull());
    ASSERT_EQ(10 * 10 * 6, side.size());
    EXPECT_EQ(2 * 10 * 10 * 6, side.get().getVertexCount());
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    for ( int i = 0; i < side.size(); i++ ) {
        const Vector3Dd p = side.position(i);
        EXPECT_NEAR(p.x() * p.y(), p.z(), 1e-5);
        EXPECT_NEAR((p.x() + 1) / 4, side.get().getUvs().get(2 * i), 1e-5);
        EXPECT_NEAR(p.y() / 2, side.get().getUvs().get(2 * i + 1), 1e-5);
    }
    ASSERT_FALSE(flat.isNull());
    EXPECT_NEAR(1.0, flat.area(), 1e-5);
    EXPECT_NEAR(0.5, flat.position(7).z(), 1e-6);
}

TEST(GeometryTessellatorMeshesTest, given_flatBicubicPatches_when_tessellated_then_theyHaveTheirAreaAndNormal)
{
    // 1. Arrange: a square, and a triangle with a side of the net collapsed
    Vector3Dd net[4][4];
    ParametricBiCubicPatch square;
    initControlPoints(net, false);
    square.buildBezierPatch(net);
    square.setApproximationSteps(4);
    ParametricBiCubicPatch triangle;
    initControlPoints(net, true);
    triangle.buildBezierPatch(net);
    triangle.setApproximationSteps(4);
    ParametricBiCubicPatch point;
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            net[i][j] = Vector3Dd(1, 1, 1);
        }
    }
    point.buildBezierPatch(net);

    // Action
    const FrontSide squareSide(&square, false);
    const FrontSide triangleSide(&triangle, false);
    const FrontSide pointSide(&point, false);

    // Assert
    ASSERT_EQ(4 * 4 * 6, squareSide.size());
    EXPECT_EQ(2 * 4 * 4 * 6, squareSide.get().getVertexCount());
    EXPECT_NEAR(1.0, squareSide.area(), 1e-5);
    EXPECT_NEAR(0.5, triangleSide.area(), 1e-5);
    EXPECT_TRUE(squareSide.hasNormalsOfItsFrontSide());
    EXPECT_TRUE(triangleSide.hasNormalsOfItsFrontSide());
    for ( int i = 0; i < triangleSide.size(); i++ ) {
        EXPECT_NEAR(1.0, std::fabs(squareSide.normal(i).z()), 1e-5);
        EXPECT_NEAR(1.0, std::fabs(triangleSide.normal(i).z()), 1e-5);
    }
    EXPECT_EQ(0, pointSide.size());
}

TEST(GeometryTessellatorMeshesTest, given_subdividedBezierPatch_when_tessellated_then_isAGridOfItsSteps)
{
    // 1. Arrange
    Vector3Dd net[4][4];
    initControlPoints(net, false);
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    const int steps = GeometryTessellator::BEZIER_TESSELLATION_STEPS;

    // Action
    const FrontSide side(&patch, false);

    // Assert
    ASSERT_FALSE(side.isNull());
    EXPECT_EQ(steps * steps * 6, side.size());
    EXPECT_EQ(2 * steps * steps * 6, side.get().getVertexCount());
    EXPECT_NEAR(1.0, side.area(), 1e-5);
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
}

TEST(GeometryTessellatorMeshesTest, given_voxels_when_tessellated_then_onlyTheirBoundaryHasFaces)
{
    // 1. Arrange: voxels of 1 x 0.5 x 0.25; the last one is below the threshold
    VoxelVolume volume;
    volume.init(2, 4, 8);
    volume.putVoxel(0, 0, 0, 100);
    volume.putVoxel(0, 1, 0, 101);
    volume.putVoxel(1, 3, 7, 100);
    volume.putVoxel(1, 0, 0, 99);
    volume.setThreshold(100);
    VoxelVolume empty;
    empty.init(2, 2, 2);

    // Action
    const FrontSide side(&volume, false);

    // Assert: a pair of voxels has 10 faces, and one alone 6
    ASSERT_FALSE(side.isNull());
    EXPECT_EQ((10 + 6) * 6, side.size());
    EXPECT_TRUE(side.isClosed());
    EXPECT_TRUE(side.hasNormalsOfItsFrontSide());
    EXPECT_NEAR(3 * 0.125, side.volume(), 1e-6);
    double lowest = 1;
    double highest = -1;
    for ( int i = 0; i < side.size(); i++ ) {
        lowest = std::min(lowest, side.position(i).z());
        highest = std::max(highest, side.position(i).z());
    }
    EXPECT_EQ(-1.0, lowest);
    EXPECT_EQ(1.0, highest);
    EXPECT_TRUE(FrontSide(&empty, false).isNull());
}

TEST(GeometryTessellatorMeshesTest, given_implicitSpheres_when_tessellated_then_theirVerticesAreAtTheRadius)
{
    // 1. Arrange: x^2 + y^2 + z^2 = 1, 4 and a blob of density (1 - r^2)^2 over 0.25
    QuadricSurface quadric(Vector3Dd(1, 1, 1), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), -1);
    PolynomialSurface polynomial(2, false);
    polynomial.getCoefficients()[PolynomialSurface::getTermIndex(2, 2, 0, 0)] = 1;
    polynomial.getCoefficients()[PolynomialSurface::getTermIndex(2, 0, 2, 0)] = 1;
    polynomial.getCoefficients()[PolynomialSurface::getTermIndex(2, 0, 0, 2)] = 1;
    polynomial.getCoefficients()[PolynomialSurface::getTermIndex(2, 0, 0, 0)] = -4;
    BlobSolid blob(0.25, false);
    blob.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1, 1));
    Geometry* solids[3] = {&quadric, &polynomial, &blob};
    const double radii[3] = {1, 2, std::sqrt(0.5)};

    for ( int s = 0; s < 3; s++ ) {
        // Action
        const FrontSide side(solids[s], false);

        // Assert
        ASSERT_FALSE(side.isNull()) << s;
        EXPECT_TRUE(side.isClosed()) << s;
        EXPECT_TRUE(side.hasNormalsOfItsFrontSide()) << s;
        const double r = radii[s];
        for ( int i = 0; i < side.size(); i++ ) {
            ASSERT_NEAR(r, side.position(i).length(), 1e-3 * r) << s;
            // The normal points outside
            ASSERT_GT(side.position(i).dotProduct(side.normal(i)), 0.9 * r) << s;
        }
        const double volume = 4 * PI / 3 * r * r * r;
        EXPECT_NEAR(volume, side.volume(), 0.01 * volume) << s;
    }
}

TEST(GeometryTessellatorMeshesTest, given_emptyQuadric_when_tessellated_then_isNull)
{
    // 1. Arrange: x^2 + y^2 + z^2 = -1
    QuadricSurface quadric(Vector3Dd(1, 1, 1), Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 0), 1);

    // Action / Assert
    EXPECT_TRUE(FrontSide(&quadric, false).isNull());
}

TEST(GeometryTessellatorMeshesTest, given_flatHeightField_when_tessellated_then_isTheBoxUnderIt)
{
    // 1. Arrange
    HeightFieldSolid field(4, 4, Vector3Dd(0, 0, 0), Vector3Dd(2, 1, 2));
    for ( int x = 0; x < 4; x++ ) {
        for ( int z = 0; z < 4; z++ ) {
            field.setHeight(x, z, 0.5);
        }
    }

    // Action
    const FrontSide side(&field, false);

    // Assert
    ASSERT_FALSE(side.isNull());
    EXPECT_TRUE(side.isClosed());
    EXPECT_NEAR(2 * 0.5 * 2, side.volume(), 0.05);
}
