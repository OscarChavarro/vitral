#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"

static const Vector3Dd P(1, 2, 3);
static const Vector3Dd X(1, 0, 0);
static const Vector3Dd Y(0, 1, 0);
static const Vector3Dd Z(0, 0, 1);

static void expectVector(const Vector3Dd &expected, const Vector3Dd &actual) {
    EXPECT_NEAR(0, Vector3Dd::distance(expected, actual), 1e-12);
}

TEST(VertexTest, given_onlyAPosition_when_built_then_theFrameIsTheCanonicOne) {
    // Action
    const Vertex vertexes[3] = {Vertex(1, 2, 3), Vertex(P), Vertex()};

    // Assert
    for ( int i = 0; i < 3; i++ ) {
        expectVector(i < 2 ? P : Vector3Dd(0, 0, 0), vertexes[i].getPosition());
        expectVector(X, vertexes[i].getNormal());
        expectVector(Y, vertexes[i].getBinormal());
        expectVector(Z, vertexes[i].getTangent());
        EXPECT_EQ(0, vertexes[i].getU());
        EXPECT_EQ(0, vertexes[i].getV());
        EXPECT_EQ(nullptr, vertexes[i].getIncidentTriangles());
    }
}

TEST(VertexTest, given_aNormal_when_builtOrSet_then_itIsNormalized) {
    // 1. Arrange
    Vertex set(P);

    // Action
    const Vertex built(P, Vector3Dd(0, 0, 5));
    const Vertex withTexture(P, Vector3Dd(0, 0, 5), 0.25, 0.75);
    set.setNormal(Vector3Dd(0, 0, 5));

    // Assert
    expectVector(Z, built.getNormal());
    expectVector(Z, withTexture.getNormal());
    expectVector(Z, set.getNormal());
    EXPECT_EQ(0.25, withTexture.getU());
    EXPECT_EQ(0.75, withTexture.getV());
}

TEST(VertexTest, given_allTheAttributes_when_copied_then_theyAreTheSame) {
    // 1. Arrange
    Vertex vertex(P, Z, X, Y);
    java::ArrayList<Triangle> triangles;
    triangles.add(Triangle(4, 5, 6));
    vertex.setU(0.5);
    vertex.setV(0.25);
    vertex.setIncidentTriangles(&triangles);

    // Action
    const Vertex copy(vertex);
    vertex.setPosition(X);
    vertex.setBinormal(Z);
    vertex.setTangent(Z);

    // Assert
    expectVector(P, copy.getPosition());
    expectVector(Z, copy.getNormal());
    expectVector(X, copy.getBinormal());
    expectVector(Y, copy.getTangent());
    EXPECT_EQ(&triangles, copy.getIncidentTriangles());
    EXPECT_EQ(5, copy.getIncidentTriangleAt(0).getPoint1());
    EXPECT_STREQ("v <1.00, 2.00, 3.00> n <0.00, 0.00, 1.00> UV<0.50, 0.25>", copy.toString().c_str());
    expectVector(X, vertex.getPosition());
    expectVector(Z, vertex.getBinormal());
    expectVector(Z, vertex.getTangent());
}
