#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"

/**
The merge of the patches of a source level into source polygons, and the
polygon it makes.
*/
namespace {

/** Gives every mesh the level */
void
setLevels(GalerkinTestScene *scene, int level) {
    for ( int i = 0; i < scene->getMeshes().size(); i++ ) {
        scene->getMeshes().get(i)->setSourceLevel(level);
    }
}

/** Twice the area of the first loop of the polygon */
double
doubleAreaOf(const SourcePolygon *polygon, int first) {
    Vector3Dd sum(0, 0, 0);
    int i = first;
    int next = polygon->nextInLoop(i);
    while ( next != first ) {
        sum = sum.add(polygon->getVertex(i).crossProduct(polygon->getVertex(next)));
        i = next;
        next = polygon->nextInLoop(i);
    }
    sum = sum.add(polygon->getVertex(i).crossProduct(polygon->getVertex(first)));
    return sum.dotProduct(polygon->getNormal());
}

void
deleteAll(java::ArrayList<SourcePolygon *> *sources) {
    for ( int i = 0; i < sources->size(); i++ ) {
        delete sources->get(i);
    }
    sources->clear();
}

} // namespace

TEST(SourcePolygonBuilderTest, adjacentCoplanarPatchesBecomeOnePolygonWithoutCollinearVertices) {
    // Arrange: three squares in a row
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 2, 1, 0, 1);
    scene.addFloor(1, 0, 2, 1, 0, 1);
    scene.addFloor(2, 0, 2, 1, 0, 1);
    scene.buildMeshes();
    setLevels(&scene, 1);
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 1, &sources);

    // Assert: a rectangle of 3 x 1
    ASSERT_EQ(1, sources.size());
    const SourcePolygon *polygon = sources.get(0);
    EXPECT_EQ(0, polygon->getIndex());
    EXPECT_EQ(1, polygon->getLevel());
    EXPECT_EQ(4, polygon->getNumberOfVertices());
    EXPECT_EQ(3, polygon->getNumberOfMembers());
    EXPECT_EQ(2, polygon->getMember(2));
    EXPECT_NEAR(6.0, doubleAreaOf(polygon, 0), 1.0e-9);
    EXPECT_DOUBLE_EQ(0.0, polygon->getMinimum().x());
    EXPECT_DOUBLE_EQ(3.0, polygon->getMaximum().x());
    EXPECT_DOUBLE_EQ(1.0, polygon->getMaximum().y());
    EXPECT_DOUBLE_EQ(1.0, polygon->getNormal().z());
    EXPECT_DOUBLE_EQ(-2.0, polygon->getConstant());
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_EQ(0, scene.getMeshes().get(i)->getSourcePolygonIndex());
    }
    deleteAll(&sources);
}

TEST(SourcePolygonBuilderTest, aRingOfPatchesHasAnOuterLoopAndAHole) {
    // Arrange: the eight squares around the middle one of a 3 x 3 grid
    GalerkinTestScene scene;
    for ( int i = 0; i < 9; i++ ) {
        if ( i != 4 ) {
            scene.addFloor(i % 3, i / 3, 0, 1, 0, 1);
        }
    }
    scene.buildMeshes();
    setLevels(&scene, 1);
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 1, &sources);

    // Assert: a loop around 9 squares and one, reversed, around the hole
    ASSERT_EQ(1, sources.size());
    const SourcePolygon *polygon = sources.get(0);
    ASSERT_EQ(8, polygon->getNumberOfVertices());
    EXPECT_EQ(0, polygon->nextInLoop(3));
    EXPECT_EQ(4, polygon->nextInLoop(7));
    EXPECT_NEAR(18.0, doubleAreaOf(polygon, 0), 1.0e-9);
    EXPECT_NEAR(-2.0, doubleAreaOf(polygon, 4), 1.0e-9);
    deleteAll(&sources);
}

TEST(SourcePolygonBuilderTest, patchesApartInPlaneMaterialOrLevelAreNotMerged) {
    // Arrange: a floor and a wall that share an edge, a coplanar square of other
    // material, a parallel square above, and one of level 2
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0, 1);
    scene.addRectangle(Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 0, 1);
    scene.addFloor(1, 0, 0, 1, 0.5, 0);
    scene.addFloor(0, 0, 1, 1, 0, 1);
    scene.addFloor(0, 1, 0, 1, 0, 1);
    scene.buildMeshes();
    setLevels(&scene, 1);
    scene.getMeshes().get(4)->setSourceLevel(2);
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 2, &sources);

    // Assert: one polygon per patch, in the order of the patches inside a level
    ASSERT_EQ(5, sources.size());
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(1, sources.get(i)->getNumberOfMembers());
        EXPECT_EQ(i, scene.getMeshes().get(i)->getSourcePolygonIndex());
    }
    EXPECT_EQ(2, sources.get(4)->getLevel());
    deleteAll(&sources);
}

TEST(SourcePolygonBuilderTest, patchesWithoutLevelGiveNoPolygon) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 3, &sources);

    // Assert
    EXPECT_EQ(0, sources.size());
    EXPECT_EQ(-1, scene.getMeshes().get(0)->getSourcePolygonIndex());
}

TEST(SourcePolygonBuilderTest, aTessellatedLuminaireHasNoSourcePolygons) {
    // Arrange: a fan of n triangles of different slopes around one apex
    GalerkinTestScene few;
    GalerkinTestScene many;
    for ( int i = 0; i < 12; i++ ) {
        const double a = 2.0 * M_PI * i / 12.0;
        const double b = 2.0 * M_PI * (i + 1) / 12.0;
        few.addTriangle(
            Vector3Dd(0, 0, 1), Vector3Dd(std::cos(a), std::sin(a), 0), Vector3Dd(std::cos(b), std::sin(b), 0), 0, 1);
    }
    for ( int i = 0; i < 13; i++ ) {
        const double a = 2.0 * M_PI * i / 13.0;
        const double b = 2.0 * M_PI * (i + 1) / 13.0;
        many.addTriangle(
            Vector3Dd(0, 0, 1), Vector3Dd(std::cos(a), std::sin(a), 0), Vector3Dd(std::cos(b), std::sin(b), 0), 0, 1);
    }
    few.buildMeshes();
    many.buildMeshes();
    setLevels(&few, 1);
    setLevels(&many, 1);
    java::ArrayList<SourcePolygon *> fewSources;
    java::ArrayList<SourcePolygon *> manySources;

    // Act
    SourcePolygonBuilder::build(&few.getMeshes(), 1, &fewSources);
    SourcePolygonBuilder::build(&many.getMeshes(), 1, &manySources);

    // Assert: at most 12 polygons per luminaire
    EXPECT_EQ(12, fewSources.size());
    EXPECT_EQ(0, manySources.size());
    deleteAll(&fewSources);
}

TEST(SourcePolygonBuilderTest, aBoundaryThatDoesNotChainGivesAPolygonPerPatch) {
    // Arrange: two triangles that overlap: they share two vertices but
    // go over the common edge in the same direction. The third one lies on
    // the other side of that edge and cancels it only once
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0, 1);
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), 0, 1);
    scene.addTriangle(Vector3Dd(1, 0, 0), Vector3Dd(0, 0, 0), Vector3Dd(0, -1, 0), 0, 1);
    scene.buildMeshes();
    setLevels(&scene, 1);
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 1, &sources);

    // Assert: every patch belongs to a polygon that covers it
    int members = 0;
    for ( int i = 0; i < sources.size(); i++ ) {
        members += sources.get(i)->getNumberOfMembers();
        EXPECT_GE(sources.get(i)->getNumberOfVertices(), 3);
    }
    EXPECT_EQ(3, members);
    deleteAll(&sources);
}

TEST(SourcePolygonBuilderTest, aTJunctionInTheBoundaryGivesAPolygonPerPatch) {
    // Arrange: over the edge from (0, 0) to (2, 0) of a rectangle, two squares
    // have an edge each: between them they close a loop without area. A triangle
    // on the other side joins the rectangle and the squares into one group
    GalerkinTestScene scene;
    scene.addRectangle(Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 1, 0), 0, 1);
    scene.addFloor(0, -1, 0, 1, 0, 1);
    scene.addFloor(1, -1, 0, 1, 0, 1);
    scene.addTriangle(Vector3Dd(2, -1, 0), Vector3Dd(3, 0, 0), Vector3Dd(2, 0, 0), 0, 1);
    scene.addTriangle(Vector3Dd(2, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(2, 1, 0), 0, 1);
    scene.buildMeshes();
    setLevels(&scene, 1);
    java::ArrayList<SourcePolygon *> sources;

    // Act
    SourcePolygonBuilder::build(&scene.getMeshes(), 1, &sources);

    // Assert: the area of the patches is the area of the polygons
    int members = 0;
    for ( int i = 0; i < sources.size(); i++ ) {
        members += sources.get(i)->getNumberOfMembers();
        EXPECT_EQ(i, sources.get(i)->getIndex());
        EXPECT_EQ(sources.get(i)->getMember(0) < 3 ? 4 : 3, sources.get(i)->getNumberOfVertices());
    }
    EXPECT_EQ(5, sources.size());
    EXPECT_EQ(5, members);
    deleteAll(&sources);
}

TEST(SourcePolygonBuilderTest, nextInLoopOfAVertexOfNoLoopIsItself) {
    // Arrange: vertices without loops, and an empty polygon
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<int> none;
    const SourcePolygon empty(0, 1, Vector3Dd(0, 0, 1), 0.0, vertices, none, none);
    vertices.add(Vector3Dd(1, 5, 3));
    vertices.add(Vector3Dd(4, 2, 6));
    const SourcePolygon polygon(7, 2, Vector3Dd(0, 0, 1), 0.0, vertices, none, none);

    // Act / Assert
    EXPECT_EQ(1, polygon.nextInLoop(1));
    EXPECT_EQ(7, polygon.getIndex());
    EXPECT_DOUBLE_EQ(1.0, polygon.getMinimum().x());
    EXPECT_DOUBLE_EQ(2.0, polygon.getMinimum().y());
    EXPECT_DOUBLE_EQ(6.0, polygon.getMaximum().z());
    EXPECT_EQ(0, empty.getNumberOfVertices());
}
