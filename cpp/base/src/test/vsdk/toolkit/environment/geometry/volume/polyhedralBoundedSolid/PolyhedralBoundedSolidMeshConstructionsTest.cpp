#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/**
Solids built from polygon meshes: with handles, with several shells, and the
meshes which are not a closed oriented surface.
C++ counterpart of Java's `PolyhedralBoundedSolidMeshConstructionsTest`.
*/
static const int SIZE = 8;

static int nodeOf(int x, int y, int z)
{
    return x + SIZE * (y + SIZE * z);
}

static java::ArrayList<Vector3Dd> createNodes()
{
    java::ArrayList<Vector3Dd> nodes;
    for ( int z = 0; z < SIZE; z++ ) {
        for ( int y = 0; y < SIZE; y++ ) {
            for ( int x = 0; x < SIZE; x++ ) {
                nodes.add(Vector3Dd(x, y, z));
            }
        }
    }
    return nodes;
}

static java::ArrayList<int> polygonOf(int a, int b, int c, int d)
{
    java::ArrayList<int> polygon;
    polygon.add(a);
    polygon.add(b);
    polygon.add(c);
    polygon.add(d);
    return polygon;
}

static java::ArrayList<int> triangleOf(int a, int b, int c)
{
    java::ArrayList<int> polygon;
    polygon.add(a);
    polygon.add(b);
    polygon.add(c);
    return polygon;
}

// The cells are characters of rows (x) of layers (y), one after another in z
static bool isFull(const java::String& cells, int nx, int ny, int nz, int x, int y, int z)
{
    if ( x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz ) {
        return false;
    }
    return cells.charAt(x + nx * (y + ny * z)) == '#';
}

// The squares between the full cells and the empty ones
static java::ArrayList<java::ArrayList<int> > boundaryOf(const java::String& cells, int nx, int ny, int nz)
{
    java::ArrayList<java::ArrayList<int> > faces;
    for ( int z = 0; z < nz; z++ ) {
        for ( int y = 0; y < ny; y++ ) {
            for ( int x = 0; x < nx; x++ ) {
                if ( !isFull(cells, nx, ny, nz, x, y, z) ) {
                    continue;
                }
                if ( !isFull(cells, nx, ny, nz, x - 1, y, z) ) {
                    faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x, y, z + 1),
                        nodeOf(x, y + 1, z + 1), nodeOf(x, y + 1, z)));
                }
                if ( !isFull(cells, nx, ny, nz, x + 1, y, z) ) {
                    faces.add(polygonOf(nodeOf(x + 1, y, z), nodeOf(x + 1, y + 1, z),
                        nodeOf(x + 1, y + 1, z + 1), nodeOf(x + 1, y, z + 1)));
                }
                if ( !isFull(cells, nx, ny, nz, x, y - 1, z) ) {
                    faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x + 1, y, z),
                        nodeOf(x + 1, y, z + 1), nodeOf(x, y, z + 1)));
                }
                if ( !isFull(cells, nx, ny, nz, x, y + 1, z) ) {
                    faces.add(polygonOf(nodeOf(x, y + 1, z), nodeOf(x, y + 1, z + 1),
                        nodeOf(x + 1, y + 1, z + 1), nodeOf(x + 1, y + 1, z)));
                }
                if ( !isFull(cells, nx, ny, nz, x, y, z - 1) ) {
                    faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x, y + 1, z),
                        nodeOf(x + 1, y + 1, z), nodeOf(x + 1, y, z)));
                }
                if ( !isFull(cells, nx, ny, nz, x, y, z + 1) ) {
                    faces.add(polygonOf(nodeOf(x, y, z + 1), nodeOf(x + 1, y, z + 1),
                        nodeOf(x + 1, y + 1, z + 1), nodeOf(x, y + 1, z + 1)));
                }
            }
        }
    }
    return faces;
}

// The Euler characteristic of a surface is 2 for each shell, less 2 for each handle
static void expectSolid(const java::String& cells, int nx, int ny, int nz, int shells, int handles)
{
    const java::ArrayList<Vector3Dd> nodes = createNodes();
    const java::ArrayList<java::ArrayList<int> > faces = boundaryOf(cells, nx, ny, nz);
    SolidPtr solid(PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(nodes, faces));
    const PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(solid.get());

    EXPECT_EQ(faces.size(), solid->getPolygonsList().size());
    EXPECT_EQ(2 * faces.size(), solid->getEdgesList().size());
    EXPECT_EQ(shells, summary.getShellCount());
    EXPECT_EQ(2 * shells - 2 * handles, summary.getAdjustedEulerCharacteristic());
    EXPECT_FALSE(summary.hasUniversalContradiction());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid.get()));
}

static void expectRejected(const java::ArrayList<java::ArrayList<int> >& faces)
{
    const java::ArrayList<Vector3Dd> nodes = createNodes();
    EXPECT_THROW(PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(nodes, faces),
        java::IllegalArgumentException);
}

TEST(PolyhedralBoundedSolidMeshConstructionsTest, given_meshesWithHandles_when_built_then_theTopologyIsTheOneOfTheMesh)
{
    // One cell, a ring, two holes, four holes, and the edges of a cube
    expectSolid("#", 1, 1, 1, 1, 0);
    expectSolid("####.####", 3, 3, 1, 1, 1);
    expectSolid("######.#.######", 5, 3, 1, 1, 2);
    expectSolid("######.#.#######.#.######", 5, 5, 1, 1, 4);
    expectSolid("####.#####.#...#.#####.####", 3, 3, 3, 1, 5);
}

TEST(PolyhedralBoundedSolidMeshConstructionsTest, given_ringsAlongTheOtherAxes_when_built_then_theTopologyIsTheSame)
{
    expectSolid("####.####", 3, 1, 3, 1, 1);
    expectSolid("####.####", 1, 3, 3, 1, 1);
    expectSolid("######.#.#######.#.######", 5, 1, 5, 1, 4);
    expectSolid("######.#.#######.#.######", 1, 5, 5, 1, 4);
}

TEST(PolyhedralBoundedSolidMeshConstructionsTest, given_severalComponents_when_built_then_eachOneIsAShell)
{
    // Two cells apart, and a closed cavity inside a cube
    expectSolid("#.#", 3, 1, 1, 2, 0);
    expectSolid("#############.#############", 3, 3, 3, 2, 0);
}

TEST(PolyhedralBoundedSolidMeshConstructionsTest, given_noFaces_when_built_then_thereIsNoSolid)
{
    const java::ArrayList<Vector3Dd> nodes = createNodes();
    const java::ArrayList<java::ArrayList<int> > faces;
    EXPECT_EQ(nullptr, PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(nodes, faces));
}

TEST(PolyhedralBoundedSolidMeshConstructionsTest, given_meshesWhichAreNotAClosedSurface_when_built_then_areRejected)
{
    // 1. Arrange
    java::ArrayList<java::ArrayList<int> > open = boundaryOf("#", 1, 1, 1);
    open.remove(open.size() - 1);
    java::ArrayList<java::ArrayList<int> > repeatedFace = boundaryOf("#", 1, 1, 1);
    repeatedFace.add(repeatedFace.get(0));
    java::ArrayList<java::ArrayList<int> > twoVertices = boundaryOf("#", 1, 1, 1);
    java::ArrayList<int> segment;
    segment.add(0);
    segment.add(1);
    twoVertices.add(segment);
    java::ArrayList<java::ArrayList<int> > repeatedVertex;
    repeatedVertex.add(triangleOf(0, 0, 1));
    java::ArrayList<java::ArrayList<int> > unknownVertex;
    unknownVertex.add(triangleOf(-1, 0, 1));
    java::ArrayList<java::ArrayList<int> > vertexTooLarge;
    vertexTooLarge.add(triangleOf(SIZE * SIZE * SIZE, 0, 1));

    // Action / Assert
    expectRejected(open);
    expectRejected(repeatedFace);
    expectRejected(twoVertices);
    expectRejected(repeatedVertex);
    expectRejected(unknownVertex);
    expectRejected(vertexTooLarge);
}
