#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

// Data of the surface of a TriangleMesh at a ray hit.
static const double EPSILON = 1.0e-9;

static void addRange(ArrayList< ArrayList<int> > &ranges, int end, int index) {
    ArrayList<int> range;
    range.add(end);
    range.add(index);
    ranges.add(range);
}

// Row of unit triangles on the plane z = 0: the i-th has the corner (i, 0)
static void buildRow(TriangleMesh &mesh, int numTriangles) {
    ArrayList<Vertex> vertexes;
    ArrayList<Triangle> triangles;
    for ( int i = 0; i < numTriangles; i++ ) {
        vertexes.add(Vertex(Vector3Dd(i, 0, 0)));
        vertexes.add(Vertex(Vector3Dd(i + 1, 0, 0)));
        vertexes.add(Vertex(Vector3Dd(i, 1, 0)));
        triangles.add(Triangle(3*i, 3*i + 1, 3*i + 2));
    }
    mesh.setVertexes(vertexes, FALSE, FALSE, FALSE, FALSE);
    mesh.setTriangles(triangles);
}

TEST(TriangleMeshSurfaceDataTest, InterpolatesTheVertexDataForAnyOrientation) {
    // Second and third vertexes of the triangle: the first one is the origin
    const double cases[][6] = {
        {1, 0, 0, 0, 1, 0}, {0, 1, 0, 0, 0, 1}, {0, 0, 1, 1, 0, 0},
        {1, 1, -1, 0, 1, -1}, {0, 2, -2, 3, 1, -1}, {1, 2, 3, -2, 1, 1}
    };
    for ( int i = 0; i < 6; i++ ) {
        // 1. Arrange
        const Vector3Dd p1(cases[i][0], cases[i][1], cases[i][2]);
        const Vector3Dd p2(cases[i][3], cases[i][4], cases[i][5]);
        const Vector3Dd n0 = p1.crossProduct(p2).normalized();
        const Vector3Dd n1 = n0.add(p1.multiply(0.1)).normalized();
        const Vector3Dd n2 = n0.add(p2.multiply(0.1)).normalized();
        const Vector3Dd target = p1.multiply(0.5).add(p2.multiply(0.2));
        const Vector3Dd normal =
            n0.multiply(0.3).add(n1.multiply(0.5)).add(n2.multiply(0.2)).normalized();
        TriangleMesh mesh;
        ArrayList<Vertex> vertexes;
        ArrayList<Triangle> triangles;
        RayHit front;
        RayHit back;
        vertexes.add(Vertex(Vector3Dd(0, 0, 0), n0, 10, 100));
        vertexes.add(Vertex(p1, n1, 20, 100));
        vertexes.add(Vertex(p2, n2, 10, 200));
        triangles.add(Triangle(0, 1, 2));
        mesh.setVertexes(vertexes, TRUE, FALSE, FALSE, TRUE);
        mesh.setTriangles(triangles);

        // Action
        const BOOLEAN frontHit = mesh.doIntersectionFirstHit(
            Ray(target.add(n0.multiply(3)), n0.multiply(-1)), &front);
        const BOOLEAN backHit = mesh.doIntersectionFirstHit(
            Ray(target.subtract(n0.multiply(3)), n0), &back);

        // Assert
        ASSERT_TRUE(frontHit);
        ASSERT_TRUE(backHit);
        EXPECT_NEAR(15.0, front.getU(), EPSILON);
        EXPECT_NEAR(120.0, front.getV(), EPSILON);
        EXPECT_NEAR(15.0, back.getU(), EPSILON);
        EXPECT_NEAR(120.0, back.getV(), EPSILON);
        EXPECT_NEAR(0.0, front.getNormal().subtract(normal).length(), EPSILON);
        EXPECT_NEAR(0.0, back.getNormal().add(normal).length(), EPSILON);
    }
}

// The first range used to be ignored
TEST(TriangleMeshSurfaceDataTest, GivesTheMaterialAndTextureOfTheRange) {
    // 1. Arrange
    const int expectedMaterials[5] = {2, 0, 0, 1, 0};
    // -1 for the triangles without texture
    const int expectedTextures[5] = {1, 1, -1, 0, -1};
    SimpleMaterial materials[3];
    RGBImageUncompressed textures[2];
    TriangleMesh mesh;
    ArrayList<SimpleMaterial*> materialList;
    ArrayList<Image*> textureList;
    ArrayList< ArrayList<int> > materialRanges;
    ArrayList< ArrayList<int> > textureRanges;
    int i;
    buildRow(mesh, 5);
    for ( i = 0; i < 3; i++ ) {
        materialList.add(&materials[i]);
    }
    for ( i = 0; i < 2; i++ ) {
        textureList.add(&textures[i]);
    }
    addRange(materialRanges, 1, 2);
    addRange(materialRanges, 3, 0);
    addRange(materialRanges, 4, 1);
    addRange(textureRanges, 2, 2);
    addRange(textureRanges, 3, 0);
    addRange(textureRanges, 4, 1);
    mesh.setMaterials(materialList);
    mesh.setOwnsMaterials(FALSE);
    mesh.setMaterialRanges(materialRanges);
    mesh.setTextures(textureList);
    mesh.setTextureRanges(textureRanges);

    for ( i = 0; i < 5; i++ ) {
        RayHit hit;

        // Action
        const BOOLEAN found = mesh.doIntersectionFirstHit(
            Ray(Vector3Dd(i + 0.25, 0.25, 5), Vector3Dd(0, 0, -1)), &hit);

        // Assert
        ASSERT_TRUE(found);
        EXPECT_EQ(expectedMaterials[i], hit.getMaterialIndex());
        EXPECT_TRUE(mesh.getTextureOfTriangle(hit.getTriangleIndex()) ==
            (expectedTextures[i] < 0 ? (Image *)0 : (Image *)&textures[expectedTextures[i]]));
    }
}

VITRAL_TEST_MAIN()
