#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

// Data of the surface of a TriangleMesh at a ray hit.
static const double EPSILON = 1.0e-9;

static void addRange(java::ArrayList< java::ArrayList<int> > &ranges, int end, int index) {
    java::ArrayList<int> range;
    range.add(end);
    range.add(index);
    ranges.add(range);
}

// Row of unit triangles on the plane z = 0: the i-th has the corner (i, 0)
static void buildRow(TriangleMesh &mesh, int numTriangles) {
    java::ArrayList<Vertex> vertexes;
    java::ArrayList<Triangle> triangles;
    for ( int i = 0; i < numTriangles; i++ ) {
        vertexes.add(Vertex(Vector3Dd(i, 0, 0)));
        vertexes.add(Vertex(Vector3Dd(i + 1, 0, 0)));
        vertexes.add(Vertex(Vector3Dd(i, 1, 0)));
        triangles.add(Triangle(3*i, 3*i + 1, 3*i + 2));
    }
    mesh.setVertexes(vertexes, false, false, false, false);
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
        java::ArrayList<Vertex> vertexes;
        java::ArrayList<Triangle> triangles;
        RayHit front;
        RayHit back;
        vertexes.add(Vertex(Vector3Dd(0, 0, 0), n0, 10, 100));
        vertexes.add(Vertex(p1, n1, 20, 100));
        vertexes.add(Vertex(p2, n2, 10, 200));
        triangles.add(Triangle(0, 1, 2));
        mesh.setVertexes(vertexes, true, false, false, true);
        mesh.setTriangles(triangles);

        // Action
        const bool frontHit = mesh.doIntersectionFirstHit(
            Ray(target.add(n0.multiply(3)), n0.multiply(-1)), &front);
        const bool backHit = mesh.doIntersectionFirstHit(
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
    java::ArrayList<SimpleMaterial*> materialList;
    java::ArrayList<Image*> textureList;
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList< java::ArrayList<int> > textureRanges;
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
    mesh.setOwnsMaterials(false);
    mesh.setMaterialRanges(materialRanges);
    mesh.setTextures(textureList);
    mesh.setTextureRanges(textureRanges);

    for ( i = 0; i < 5; i++ ) {
        RayHit hit;

        // Action
        const bool found = mesh.doIntersectionFirstHit(
            Ray(Vector3Dd(i + 0.25, 0.25, 5), Vector3Dd(0, 0, -1)), &hit);

        // Assert
        ASSERT_TRUE(found);
        EXPECT_EQ(expectedMaterials[i], hit.getMaterialIndex());
        EXPECT_TRUE(mesh.getTextureOfTriangle(hit.getTriangleIndex()) ==
            (expectedTextures[i] < 0 ? (Image *)0 : (Image *)&textures[expectedTextures[i]]));
    }
}

static bool hitTriangle(const TriangleMesh &mesh, int triangle, RayHit *hit) {
    return mesh.doIntersectionFirstHit(
        Ray(Vector3Dd(triangle + 0.25, 0.25, 5), Vector3Dd(0, 0, -1)), hit);
}

static void expectVector(const Vector3Dd &expected, const Vector3Dd &actual) {
    EXPECT_NEAR(0, expected.subtract(actual).length(), EPSILON);
}

TEST(TriangleMeshSurfaceDataTest, given_aMeshWithoutRanges_when_hit_then_itGivesItsFirstMaterialAndNoTexture) {
    // 1. Arrange
    SimpleMaterial materials[2];
    RGBImageUncompressed texture;
    java::ArrayList<SimpleMaterial*> materialList;
    java::ArrayList<Image*> textureList;
    TriangleMesh mesh;
    RayHit hit;
    buildRow(mesh, 1);
    materialList.add(&materials[0]);
    materialList.add(&materials[1]);
    textureList.add(&texture);
    mesh.setMaterials(materialList);
    mesh.setOwnsMaterials(false);
    mesh.setTextures(textureList);

    // Action
    const bool found = hitTriangle(mesh, 0, &hit);

    // Assert
    ASSERT_TRUE(found);
    EXPECT_EQ(0, hit.getMaterialIndex());
    EXPECT_EQ(nullptr, mesh.getTextureOfTriangle(hit.getTriangleIndex()));
}

TEST(TriangleMeshSurfaceDataTest, given_allTheAttributes_when_aVertexIsSet_then_itIsReadBack) {
    // 1. Arrange
    TriangleMesh mesh;
    buildRow(mesh, 2);
    mesh.initVertexNormalsArray();
    mesh.initVertexBinormalsArray();
    mesh.initVertexTangentsArray();
    mesh.initVertexUvsArray();
    Vertex in(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0));
    in.setU(0.25);
    in.setV(0.75);
    Vertex out(Vector3Dd(0, 0, 0));

    // Action
    mesh.setVertexAt(4, in);
    mesh.getVertexAt(4, out);

    // Assert
    expectVector(in.getPosition(), out.getPosition());
    expectVector(in.getNormal(), out.getNormal());
    expectVector(in.getBinormal(), out.getBinormal());
    expectVector(in.getTangent(), out.getTangent());
    EXPECT_EQ(0.25, out.getU());
    EXPECT_EQ(0.75, out.getV());
}

TEST(TriangleMeshSurfaceDataTest, given_onlyPositions_when_aVertexIsSet_then_theOtherAttributesAreIgnored) {
    // 1. Arrange
    TriangleMesh mesh;
    buildRow(mesh, 1);
    Vertex out(Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0), 7, 8);

    // Action
    mesh.setVertexAt(1, Vertex(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 5, 6));
    mesh.getVertexAt(1, out);

    // Assert
    expectVector(Vector3Dd(1, 2, 3), out.getPosition());
    expectVector(Vector3Dd(0, 1, 0), out.getNormal());
    EXPECT_EQ(7, out.getU());
    EXPECT_EQ(8, out.getV());
    EXPECT_TRUE(mesh.getVertexNormals().isEmpty());
    EXPECT_TRUE(mesh.getVertexUvs().isEmpty());
}

TEST(TriangleMeshSurfaceDataTest, given_attributes_when_detached_then_theyAreNotInTheMesh) {
    // 1. Arrange
    TriangleMesh mesh;
    buildRow(mesh, 1);
    mesh.initVertexColorsArray();
    mesh.initVertexUvsArray();
    mesh.calculateNormals();
    ASSERT_EQ(9, mesh.getVertexColors().size());
    ASSERT_EQ(9, mesh.getVertexNormals().size());
    ASSERT_EQ(6, mesh.getVertexUvs().size());

    // Action
    mesh.detachColors();
    mesh.detachNormals();
    mesh.detachUvs();

    // Assert
    EXPECT_TRUE(mesh.getVertexColors().isEmpty());
    EXPECT_TRUE(mesh.getVertexNormals().isEmpty());
    EXPECT_TRUE(mesh.getVertexUvs().isEmpty());
}

TEST(TriangleMeshSurfaceDataTest, given_aMesh_when_aTriangleIsSet_then_theQueriesUseIt) {
    // 1. Arrange
    TriangleMesh mesh;
    RayHit hit;
    buildRow(mesh, 2);

    // Action
    mesh.setTriangleAt(0, Triangle(3, 4, 5));
    const bool found = hitTriangle(mesh, 0, &hit);

    // Assert
    EXPECT_FALSE(found);
}

TEST(TriangleMeshSurfaceDataTest, given_aMesh_when_testingContainment_then_onlyThePointsNearATriangleAreInTheLimit) {
    // 1. Arrange
    TriangleMesh mesh;
    buildRow(mesh, 2);

    // Action
    const int near = mesh.doContainmentTest(Vector3Dd(1.25, 0.25, 0.05), 0.1);
    const int far = mesh.doContainmentTest(Vector3Dd(1.25, 0.25, 0.2), 0.1);

    // Assert
    EXPECT_EQ((int)Geometry::LIMIT, near);
    EXPECT_EQ((int)Geometry::OUTSIDE, far);
}

TEST(TriangleMeshSurfaceDataTest, given_materialsAndTextures_when_convertedToText_then_theirRangesAreListed) {
    // 1. Arrange
    SimpleMaterial material;
    RGBImageUncompressed texture;
    java::ArrayList<SimpleMaterial*> materials;
    java::ArrayList<Image*> textures;
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList< java::ArrayList<int> > textureRanges;
    TriangleMesh plain;
    TriangleMesh full;
    buildRow(plain, 1);
    buildRow(full, 2);
    materials.add(&material);
    textures.add(&texture);
    addRange(materialRanges, 2, 0);
    addRange(textureRanges, 2, 1);
    full.setMaterials(materials);
    full.setOwnsMaterials(false);
    full.setMaterialRanges(materialRanges);
    full.setTextures(textures);
    full.setTextureRanges(textureRanges);

    // Action
    const java::String plainText = plain.toString();
    const java::String fullText = full.toString();

    // Assert
    static const char *const PLAIN[6] = {"Number of triangles:1", "Number of vertexes:3",
        "No materials", "No textures", "No material ranges", "No texture ranges"};
    static const char *const FULL[4] = {"1 materials", "1 textures", ". 2 -> 0", ". 2 -> 1"};
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_TRUE(plainText.contains(PLAIN[i])) << PLAIN[i];
    }
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_TRUE(fullText.contains(FULL[i])) << FULL[i];
    }
}
