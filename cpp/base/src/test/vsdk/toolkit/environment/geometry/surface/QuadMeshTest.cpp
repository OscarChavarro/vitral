#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"

static const double EPSILON = 1e-9;

// Two unit quads with the edge x = 0 in common: one on z = 0, the other on x = 0
static void buildCorner(QuadMesh &mesh) {
    static const double POSITIONS[18] = {
        0, 0, 0,  1, 0, 0,  1, 1, 0,  0, 1, 0,  0, 0, 1,  0, 1, 1};
    mesh.initVertexPositionsArray(6);
    for ( int i = 0; i < 18; i++ ) {
        mesh.getVertexPositions().set(i, POSITIONS[i]);
    }
    mesh.initQuadArrays(2);
    mesh.setQuadAt(0, 0, 1, 2, 3);
    mesh.setQuadAt(1, 0, 3, 5, 4);
}

static void expectValues(const double *expected, int n, const java::ArrayList<double> &actual) {
    ASSERT_EQ(n, actual.size());
    for ( int i = 0; i < n; i++ ) {
        EXPECT_NEAR(expected[i], actual.get(i), EPSILON) << i;
    }
}

static void expectPoint(const Vector3Dd &expected, const Vector3Dd &actual) {
    EXPECT_NEAR(0, Vector3Dd::distance(expected, actual), EPSILON);
}

TEST(QuadMeshTest, given_onlyPositionsAndNormals_when_aVertexIsSet_then_itIsReadBack) {
    // 1. Arrange
    QuadMesh withoutNormals;
    QuadMesh mesh;
    buildCorner(withoutNormals);
    buildCorner(mesh);
    mesh.initVertexNormalsArray();
    const Vertex in(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), 5, 6);
    Vertex out(Vector3Dd(), Vector3Dd(0, 1, 0), 7, 8);
    Vertex outWithoutNormal(Vector3Dd(), Vector3Dd(0, 1, 0), 7, 8);

    // Action
    mesh.setVertexAt(2, in);
    mesh.getVertexAt(2, out);
    withoutNormals.setVertexAt(2, in);
    withoutNormals.getVertexAt(2, outWithoutNormal);

    // Assert
    expectPoint(in.getPosition(), out.getPosition());
    expectPoint(in.getNormal(), out.getNormal());
    EXPECT_EQ(7, out.getU());
    EXPECT_EQ(8, out.getV());
    expectPoint(in.getPosition(), outWithoutNormal.getPosition());
    expectPoint(Vector3Dd(0, 1, 0), outWithoutNormal.getNormal());
}

TEST(QuadMeshTest, given_allTheAttributes_when_aVertexIsSet_then_itIsReadBack) {
    // 1. Arrange
    QuadMesh mesh;
    buildCorner(mesh);
    mesh.initVertexNormalsArray();
    for ( int i = 0; i < 18; i++ ) {
        mesh.getVertexBinormals().add(0);
        mesh.getVertexTangents().add(0);
    }
    for ( int i = 0; i < 12; i++ ) {
        mesh.getVertexUvs().add(0);
    }
    Vertex in(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    in.setU(0.25);
    in.setV(0.75);
    Vertex out;
    Vertex next;

    // Action
    mesh.setVertexAt(2, in);
    mesh.getVertexAt(2, out);
    mesh.getVertexAt(3, next);

    // Assert
    expectPoint(in.getPosition(), out.getPosition());
    expectPoint(in.getNormal(), out.getNormal());
    expectPoint(in.getBinormal(), out.getBinormal());
    expectPoint(in.getTangent(), out.getTangent());
    EXPECT_EQ(0.25, out.getU());
    EXPECT_EQ(0.75, out.getV());
    expectPoint(Vector3Dd(0, 1, 0), next.getPosition());
    expectPoint(Vector3Dd(0, 0, 0), next.getBinormal());
}

TEST(QuadMeshTest, given_twoQuads_when_calculatingNormals_then_theCommonVerticesHaveTheAverage) {
    // 1. Arrange
    const double half = std::sqrt(0.5);
    const double expected[18] = {
        half, 0, half,  0, 0, 1,  0, 0, 1,  half, 0, half,  1, 0, 0,  1, 0, 0};
    QuadMesh mesh;
    buildCorner(mesh);

    // Action
    mesh.calculateNormals();
    mesh.calculateNormals();

    // Assert
    expectValues(expected, 18, mesh.getVertexNormals());
}

TEST(QuadMeshTest, given_aQuadWithAWrongIndex_when_calculatingNormals_then_itIsSkipped) {
    // 1. Arrange
    static const double EXPECTED[18] = {
        0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 0,  0, 0, 0};
    QuadMesh mesh;
    buildCorner(mesh);
    mesh.setQuadAt(1, 0, 3, 5, 6);

    // Action
    mesh.calculateNormals();

    // Assert
    expectValues(EXPECTED, 18, mesh.getVertexNormals());
}

TEST(QuadMeshTest, given_vertexes_when_set_then_thePositionsAndNormalsAreCopied) {
    // 1. Arrange
    static const double POSITIONS[6] = {1, 2, 3, 4, 5, 6};
    static const double NORMALS[6] = {0, 0, 1, 0, 1, 0};
    java::ArrayList<Vertex> vertexes;
    vertexes.add(Vertex(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1)));
    vertexes.add(Vertex(Vector3Dd(4, 5, 6), Vector3Dd(0, 1, 0)));
    QuadMesh mesh;

    // Action
    mesh.setVertexes(vertexes);
    mesh.initVertexColorsArray();

    // Assert
    EXPECT_EQ(2, mesh.getNumVertices());
    expectValues(POSITIONS, 6, mesh.getVertexPositions());
    expectValues(NORMALS, 6, mesh.getVertexNormals());
    EXPECT_EQ(6, mesh.getVertexColors().size());
    EXPECT_TRUE(mesh.getVertexTangents().isEmpty());
    EXPECT_TRUE(mesh.getVertexBinormals().isEmpty());
    EXPECT_TRUE(mesh.getVertexUvs().isEmpty());
}

TEST(QuadMeshTest, given_aMesh_when_aRayHitsAQuad_then_bothHalvesAreHit) {
    // 1. Arrange
    QuadMesh mesh;
    buildCorner(mesh);
    const Ray first(Vector3Dd(0.8, 0.2, 2), Vector3Dd(0, 0, -1));
    const Ray second(Vector3Dd(0.2, 0.8, 2), Vector3Dd(0, 0, -1));
    const Ray miss(Vector3Dd(1.2, 0.8, 2), Vector3Dd(0, 0, -1));
    RayHit hit;
    RayHit extra;

    // Action
    Ray *firstHit = mesh.doIntersectionFirstHit(first);
    Ray *secondHit = mesh.doIntersectionFirstHit(second);
    Ray *missHit = mesh.doIntersectionFirstHit(miss);
    const bool found = mesh.doIntersectionFirstHit(first, &hit);
    mesh.doExtraInformation(first, 2, &extra);

    // Assert
    ASSERT_NE(nullptr, firstHit);
    ASSERT_NE(nullptr, secondHit);
    EXPECT_NEAR(2, firstHit->getT(), EPSILON);
    EXPECT_NEAR(2, secondHit->getT(), EPSILON);
    EXPECT_EQ(nullptr, missHit);
    EXPECT_TRUE(found);
    expectPoint(Vector3Dd(0.8, 0.2, 0), hit.getPoint());
    expectPoint(Vector3Dd(0.8, 0.2, 0), extra.getPoint());
    expectPoint(Vector3Dd(0, 0, 1), extra.getNormal());
    delete firstHit;
    delete secondHit;
}

TEST(QuadMeshTest, given_aMesh_when_exportedToTriangles_then_itHasTwoForEachQuad) {
    // 1. Arrange
    static const int EXPECTED[12] = {0, 1, 2, 0, 2, 3, 0, 3, 5, 0, 5, 4};
    QuadMesh mesh;
    QuadMesh withNormals;
    buildCorner(mesh);
    buildCorner(withNormals);
    mesh.setName("corner");
    withNormals.calculateNormals();

    // Action
    TriangleMeshGroup *group = mesh.exportToTriangleMeshGroup();
    TriangleMeshGroup *groupWithNormals = withNormals.exportToTriangleMeshGroup();

    // Assert
    EXPECT_STREQ("corner", mesh.getName().c_str());
    ASSERT_EQ(1, group->getMeshes().size());
    ASSERT_EQ(12, group->getMeshes().get(0).getTriangleIndexes().size());
    for ( int i = 0; i < 12; i++ ) {
        EXPECT_EQ(EXPECTED[i], group->getMeshes().get(0).getTriangleIndexes().get(i));
    }
    EXPECT_EQ(4, groupWithNormals->getMeshes().get(0).getNumTriangles());
    delete group;
    delete groupWithNormals;
}

TEST(QuadMeshTest, given_aMesh_when_askingItsSize_then_itIsTheBoxOfItsVertices) {
    // 1. Arrange
    static const double EXPECTED[6] = {0, 0, 0, 1, 1, 1};
    QuadMesh mesh;
    buildCorner(mesh);

    // Action
    double *minMax = mesh.getMinMax();
    double *emptyMinMax = QuadMesh().getMinMax();
    const java::String text = mesh.toString();

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], minMax[i]);
        EXPECT_EQ(0, emptyMinMax[i]);
    }
    EXPECT_TRUE(text.contains("Number of quads:2"));
    EXPECT_TRUE(text.contains("Number of vertexes:6"));
    EXPECT_EQ(8, mesh.getQuadIndices().size());
    delete[] minMax;
    delete[] emptyMinMax;
}
