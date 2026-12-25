#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/animation/AnimationEvent.h"
#include "vsdk/toolkit/animation/Md2AnimationListener.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"

static void buildAnimated(Md2Mesh &mesh) {
    // The names are stored in 16 bytes, filled with zeros and garbage: the
    // text of java::String ends at the first zero
    static const char *const NAMES[6] = {"stand1\0\0ab", "stand2", "stand10", "run1", "run2 ", "death"};
    for ( int i = 0; i < 6; i++ ) {
        mesh.getFrameNames().add(NAMES[i]);
    }
}

TEST(Md2MeshTest, given_framesWithNames_when_askingAnAnimation_then_itGivesItsFrames) {
    // 1. Arrange
    static const short EXPECTED[4][2] = {{0, 2}, {3, 4}, {5, 5}, {0, 0}};
    static const char *const NAMES[4] = {"stand", " run ", "death", "fly"};
    Md2Mesh mesh;
    buildAnimated(mesh);

    for ( short i = 0; i < 4; i++ ) {
        short byIndex[2] = {9, 9};
        short byName[2] = {9, 9};

        // Action
        mesh.returnStartEndAnim(i, byIndex);
        mesh.returnStartEndAnim(java::String(NAMES[i]), byName);

        // Assert
        EXPECT_EQ(EXPECTED[i][0], byIndex[0]) << i;
        EXPECT_EQ(EXPECTED[i][1], byIndex[1]) << i;
        EXPECT_EQ(EXPECTED[i][0], byName[0]) << i;
        EXPECT_EQ(EXPECTED[i][1], byName[1]) << i;
    }
    EXPECT_EQ(2, mesh.getMaxAnimationInd());
    EXPECT_STREQ("stand", mesh.getAnimationName(0).c_str());
    EXPECT_STREQ("stand", mesh.getAnimationName(-1).c_str());
    EXPECT_STREQ("death", mesh.getAnimationName(7).c_str());
}

TEST(Md2MeshTest, given_noNames_when_askingAnAnimation_then_itGivesTheFrame0) {
    // 1. Arrange
    Md2Mesh mesh;
    short byIndex[2] = {5, 6};
    short byName[2] = {5, 6};

    // Action
    mesh.returnStartEndAnim(0, byIndex);
    mesh.returnStartEndAnim(java::String("stand"), byName);

    // Assert
    EXPECT_EQ(0, byIndex[0]);
    EXPECT_EQ(0, byIndex[1]);
    EXPECT_EQ(0, byName[0]);
    EXPECT_EQ(0, byName[1]);
    EXPECT_TRUE(mesh.getAnimationName(0).isEmpty());
}

TEST(Md2MeshTest, given_newNamedFrames_when_askingFirstByName_then_theAnimationsAreFound) {
    // 1. Arrange
    Md2Mesh mesh;
    buildAnimated(mesh);
    short frames[2] = {9, 9};

    // Action
    mesh.returnStartEndAnim(java::String("run"), frames);

    // Assert
    EXPECT_EQ(3, frames[0]);
    EXPECT_EQ(4, frames[1]);
}

TEST(Md2MeshTest, given_anIndexAfterTheLastAnimation_when_set_then_itStartsAgain) {
    // 1. Arrange
    Md2Mesh mesh;
    buildAnimated(mesh);
    mesh.getAnimationName(0);

    // Action
    mesh.setCurrentAnimationInd(4);
    const short current = mesh.getCurrentAnimationInd();
    mesh.setMaxAnimationInd(3);
    mesh.setCurrentAnimationInd(7);

    // Assert
    EXPECT_EQ(1, current);
    EXPECT_EQ(3, mesh.getCurrentAnimationInd());
}

TEST(Md2MeshTest, given_aFrame_when_exported_then_itIsAMeshWithItsPositions) {
    // 1. Arrange
    static const float POSITIONS[9] = {0, 0, 1, 2, 0, 1, 0, 3, 1};
    java::ArrayList<float> zeros;
    java::ArrayList<float> positions;
    java::ArrayList<int> vertexIndexes;
    java::ArrayList<int> textureIndexes;
    for ( int i = 0; i < 9; i++ ) {
        zeros.add(0);
        positions.add(POSITIONS[i]);
    }
    for ( int i = 0; i < 3; i++ ) {
        vertexIndexes.add(i);
        textureIndexes.add(7 + i);
    }
    Md2Mesh mesh;
    mesh.getFrameVertices().add(zeros);
    mesh.getFrameVertices().add(positions);
    mesh.setNumTriangles(1);

    // Action
    TriangleMesh *withoutTriangles = mesh.exportToTriangleMesh(1);
    mesh.getTriangles().add(vertexIndexes);
    mesh.getTriangles().add(textureIndexes);
    TriangleMesh *exported = mesh.exportToTriangleMesh(1);
    TriangleMesh *before = mesh.exportToTriangleMesh(-1);
    TriangleMesh *after = mesh.exportToTriangleMesh(2);

    // Assert
    ASSERT_NE(nullptr, exported);
    ASSERT_EQ(9, exported->getVertexPositions().size());
    for ( int i = 0; i < 9; i++ ) {
        EXPECT_EQ(POSITIONS[i], exported->getVertexPositions().get(i));
    }
    ASSERT_EQ(3, exported->getTriangleIndexes().size());
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_EQ(i, exported->getTriangleIndexes().get(i));
    }
    EXPECT_EQ(nullptr, withoutTriangles);
    EXPECT_EQ(nullptr, before);
    EXPECT_EQ(nullptr, after);
    delete exported;
}

TEST(Md2MeshTest, given_aListener_when_theTimeAdvances_then_theMeshHasTheTimeOfTheEvent) {
    // 1. Arrange
    Md2Mesh mesh;
    mesh.setFrameTimeSeg(0.5f);
    AnimationEvent event;
    event.setTime(2.5);
    Md2AnimationListener listener(&mesh);
    Md2AnimationListener withoutMesh(nullptr);

    // Action
    listener.tick(event);
    withoutMesh.tick(event);

    // Assert
    EXPECT_EQ(2.5f, mesh.getElapsedTimeSeg());
    EXPECT_EQ(0.5f, mesh.getFrameTimeSeg());
}
