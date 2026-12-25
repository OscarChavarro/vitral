#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.h"

/*
Checks the mesh itself, with points and constraints in small integer grids,
where the collinear and the cocircular points are the usual case and all the
coordinates are exact.
*/
namespace {

typedef _ConstrainedMesh::VertexHandle VertexHandle;
typedef _ConstrainedMesh::FaceHandle FaceHandle;

const int GRID_SIZE = 8;

// The triangles cover the area once, and no edge without constraint can be flipped
void checkMesh(const _ConstrainedMesh& mesh, const double area)
{
    double sum = 0;
    for (const FaceHandle face : mesh.finiteFaceHandles()) {
        const double faceArea = signedArea(mesh, face);
        ASSERT_GT(faceArea, 0);
        sum += faceArea;
        for (int i = 0; i < 3; ++i) {
            ASSERT_FALSE(mesh.isFlippable(face, i));
        }
    }
    ASSERT_NEAR(area, sum, 1e-9);
}

void insertSquare(_ConstrainedMesh& mesh, VertexHandle (&vertices)[GRID_SIZE + 1][GRID_SIZE + 1])
{
    for (int i = 0; i < 4; ++i) {
        const int x = i % 2 * GRID_SIZE;
        const int y = i / 2 * GRID_SIZE;
        vertices[x][y] = mesh.insert(Vector2Dd(x, y));
    }
}

// Goes from one vertex to the other by constrained edges. The crossings of
// constraints are rounded, so the edges are on the line except for that
void checkConstraint(const _ConstrainedMesh& mesh, VertexHandle from, const VertexHandle to)
{
    while (from != to) {
        const double dx = to->point().x() - from->point().x();
        const double dy = to->point().y() - from->point().y();
        const double length = java::Math::sqrt(dx * dx + dy * dy);
        double advance = length + 1e-12;
        VertexHandle next;
        for (const FaceHandle face : mesh.finiteFaceHandles()) {
            for (int i = 0; i < 3; ++i) {
                const VertexHandle v = face->vertex((i + 1) % 3) == from ? face->vertex((i + 2) % 3) :
                    face->vertex((i + 1) % 3);
                if (!face->isConstrained(i) || !face->hasVertex(from) || face->vertex(i) == from) {
                    continue;
                }
                const double x = v->point().x() - from->point().x();
                const double y = v->point().y() - from->point().y();
                const double t = (x * dx + y * dy) / length;
                if (java::Math::abs(x * dy - y * dx) / length < 1e-12 && t > 0 && t <= advance) {
                    next = v;
                    advance = t;
                }
            }
        }
        ASSERT_TRUE(next != VertexHandle());
        from = next;
    }
}

}

TEST(_ConstrainedMeshTest, given_pointsOfAGrid_when_insertedAndRemoved_then_theMeshIsDelaunay)
{
    // 1. Arrange
    java::Random random(3);
    _ConstrainedMesh mesh;
    VertexHandle vertices[GRID_SIZE + 1][GRID_SIZE + 1] = {};
    insertSquare(mesh, vertices);
    int count = 4;

    for (int k = 0; k < 600; ++k) {
        const int x = random.nextInt(GRID_SIZE + 1);
        const int y = random.nextInt(GRID_SIZE + 1);
        const bool isCorner = x % GRID_SIZE == 0 && y % GRID_SIZE == 0;

        // Action
        if (vertices[x][y] == VertexHandle()) {
            vertices[x][y] = mesh.insert(Vector2Dd(x, y));
            ++count;
        } else if (isCorner || random.nextInt(4) == 0) {
            // The same point is the same vertex
            ASSERT_EQ(vertices[x][y], mesh.insert(Vector2Dd(x, y)));
        } else {
            mesh.remove(vertices[x][y]);
            vertices[x][y] = VertexHandle();
            --count;
        }

        // Assert
        ASSERT_EQ(count, mesh.numberOfVertices());
        checkMesh(mesh, GRID_SIZE * GRID_SIZE);
    }
}

TEST(_ConstrainedMeshTest, given_constraintsOfAGrid_when_inserted_then_theyAreEdgesOfTheMesh)
{
    // Horizontal, vertical and at 45 degrees, to have many overlaps and common points
    static const int DIRECTIONS[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    java::Random random(4);

    for (int k = 0; k < 40; ++k) {
        SCOPED_TRACE(k);
        // 1. Arrange
        _ConstrainedMesh mesh;
        VertexHandle vertices[GRID_SIZE + 1][GRID_SIZE + 1] = {};
        java::ArrayList<VertexHandle> ends;
        insertSquare(mesh, vertices);

        for (int j = 0; j < 12; ++j) {
            const int* direction = DIRECTIONS[random.nextInt(4)];
            const int length = 1 + random.nextInt(GRID_SIZE);
            const int x = random.nextInt(GRID_SIZE + 1);
            const int y = random.nextInt(GRID_SIZE + 1);
            const int endX = x + length * direction[0];
            const int endY = y + length * direction[1];
            if (endX > GRID_SIZE || endY > GRID_SIZE || endY < 0) {
                continue;
            }
            const VertexHandle a = mesh.insert(Vector2Dd(x, y));
            const VertexHandle b = mesh.insert(Vector2Dd(endX, endY));
            ends.add(a);
            ends.add(b);

            // Action
            mesh.insertConstraint(a, b);

            // Assert
            for (long i = 0; i < ends.size(); i += 2) {
                checkConstraint(mesh, ends.get(i), ends.get(i + 1));
            }
            checkMesh(mesh, GRID_SIZE * GRID_SIZE);
        }
    }
}

TEST(_ConstrainedMeshTest, given_collinearPoints_when_located_then_theirPlaceInTheLineIsGiven)
{
    // 1. Arrange
    static const int ORDER[6] = {2, 5, 0, 4, 1, 3};
    _ConstrainedMesh mesh;
    VertexHandle vertices[6];
    _ConstrainedMesh::LocateType type;
    int index = 0;
    mesh.locate(Vector2Dd(0, 0), type, index);
    ASSERT_EQ(_ConstrainedMesh::OUTSIDE_AFFINE_HULL, type);
    ASSERT_EQ(-1, mesh.dimension());

    // Action
    for (int i = 0; i < 6; ++i) {
        vertices[ORDER[i]] = mesh.insert(Vector2Dd(ORDER[i], 2 * ORDER[i]));
        ASSERT_EQ(i == 0 ? 0 : 1, mesh.dimension());
        mesh.locate(Vector2Dd(ORDER[i], 2 * ORDER[i]), type, index);
        ASSERT_EQ(_ConstrainedMesh::VERTEX, type);
    }

    // Assert
    for (int i = 0; i < 6; ++i) {
        const FaceHandle vertexPlace = mesh.locate(Vector2Dd(i, 2 * i), type, index);
        ASSERT_EQ(_ConstrainedMesh::VERTEX, type);
        EXPECT_EQ(vertices[i], vertexPlace->vertex(index));
        const FaceHandle edgePlace = mesh.locate(Vector2Dd(i + 0.5, 2 * i + 1), type, index);
        ASSERT_EQ(i < 5 ? _ConstrainedMesh::EDGE : _ConstrainedMesh::OUTSIDE_CONVEX_HULL, type);
        if (i < 5) {
            EXPECT_TRUE(edgePlace->hasVertex(vertices[i]));
            EXPECT_TRUE(edgePlace->hasVertex(vertices[i + 1]));
        }
    }
    mesh.locate(Vector2Dd(-1, -2), type, index);
    EXPECT_EQ(_ConstrainedMesh::OUTSIDE_CONVEX_HULL, type);
    mesh.locate(Vector2Dd(2, 5), type, index);
    EXPECT_EQ(_ConstrainedMesh::OUTSIDE_AFFINE_HULL, type);
}

TEST(_ConstrainedMeshTest, given_aMesh_when_itsVerticesAreRemoved_then_itsDimensionDecreases)
{
    // 1. Arrange
    // Five points on a line and one out of it
    _ConstrainedMesh mesh;
    VertexHandle vertices[5];
    for (int i = 0; i < 5; ++i) {
        vertices[i] = mesh.insert(Vector2Dd(i, i));
    }
    const VertexHandle apex = mesh.insert(Vector2Dd(0, 4));
    ASSERT_EQ(2, mesh.dimension());
    checkMesh(mesh, 8);

    // Action
    mesh.remove(vertices[2]);

    // Assert
    ASSERT_EQ(2, mesh.dimension());
    checkMesh(mesh, 8);

    // Action
    mesh.remove(apex);

    // Assert
    static const int ORDER[4] = {1, 4, 0, 3};
    static const int DIMENSIONS[4] = {1, 1, 0, -1};
    ASSERT_EQ(1, mesh.dimension());
    for (int i = 0; i < 4; ++i) {
        // Action
        mesh.remove(vertices[ORDER[i]]);

        // Assert
        EXPECT_EQ(3 - i, mesh.numberOfVertices());
        EXPECT_EQ(DIMENSIONS[i], mesh.dimension());
    }

    // Action
    mesh.insert(Vector2Dd(0, 0));
    mesh.insert(Vector2Dd(1, 0));
    mesh.insert(Vector2Dd(0, 1));

    // Assert
    checkMesh(mesh, 0.5);
}

// The new vertex is in the circles of hundreds of triangles, one after the other
TEST(_ConstrainedMeshTest, given_aLongStripOfTriangles_when_aPointFlipsThem_then_theMeshIsDelaunay)
{
    // 1. Arrange
    const int n = 400;
    _ConstrainedMesh mesh;
    double area = 0;
    for (int i = 0; i < n; ++i) {
        const double x = i - n / 2;
        mesh.insert(Vector2Dd(x, x * x / 1024));
    }
    for (const FaceHandle face : mesh.finiteFaceHandles()) {
        area += signedArea(mesh, face);
    }

    // Action
    const VertexHandle v = mesh.insert(Vector2Dd(0.25, 38));

    // Assert
    checkMesh(mesh, area);
    int degree = 0;
    for (const FaceHandle face : mesh.finiteFaceHandles()) {
        degree += face->hasVertex(v) ? 1 : 0;
    }
    EXPECT_GT(degree, 100);
}

// When a crossing can not be computed, the nearest end to the other segment takes its place
TEST(_ConstrainedMeshTest, given_segments_when_askingForTheNearestEnd_then_itsPlaceIsGiven)
{
    // 1. Arrange
    // One end of each case is at 1 from the other segment, and the others are farther
    static const double CASES[4][8] = {{5, 1, 5, -4, 0, 0, 9, 0}, {5, 4, 5, -1, 0, 0, 9, 0},
        {0, 0, 9, 0, 5, 1, 5, -4}, {0, 0, 9, 0, 5, 4, 5, -1}};

    for (int k = 0; k < 4; ++k) {
        const double* v = CASES[k];
        const Vector2Dd a(v[0], v[1]);
        const Vector2Dd b(v[2], v[3]);
        const Vector2Dd c(v[4], v[5]);
        const Vector2Dd d(v[6], v[7]);
        Vector2Dd point;

        // Action
        const int nearest = limitIntersection(a, b, c, d);
        const bool found = intersection(a, b, c, d, point);

        // Assert
        EXPECT_EQ(k, nearest);
        EXPECT_TRUE(found);
        EXPECT_TRUE(point == Vector2Dd(5, 0));
        EXPECT_FALSE(intersection(a, b, Vector2Dd(20, 0), Vector2Dd(21, 0), point));
    }
}
