#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"

/**
The split of a triangle element: whatever the cut, the children cover the
parent and inherit its radiance and its discontinuity segments.
*/
namespace {

const double TOLERANCE = 1.0e-9;

DiscontinuitySegment
segment(const PatchMesh *mesh, double x0, double y0, double x1, double y1,
        DiscontinuitySegment::Type type, int level, int source) {
    return DiscontinuitySegment(
        mesh->getFrame().toPlane(Vector3Dd(x0, y0, 0)), mesh->getFrame().toPlane(Vector3Dd(x1, y1, 0)),
        type, level, source, 0);
}

double
childrenArea(const TriangleElement *element) {
    double area = 0.0;
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        area += element->getChild(i)->getArea();
    }
    return area;
}

/** Whether every child lies on one side of the vertical line x = x0 */
bool
isCutAt(const TriangleElement *element, double x0) {
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        bool left = false;
        bool right = false;
        for ( int k = 0; k < 3; k++ ) {
            left = left || element->getChild(i)->getSpaceVertex(k).x() < x0 - TOLERANCE;
            right = right || element->getChild(i)->getSpaceVertex(k).x() > x0 + TOLERANCE;
        }
        if ( left && right ) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST(TriangleSplitterTest, anElementWithoutSegmentsIsBisectedAtItsLongestEdge) {
    // Arrange: hypotenuse of length 5
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 4, 0), 0.5, 0);
    scene.buildMeshes();
    TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);
    root->setRadiance(ColorRgb(0.1, 0.2, 0.3));
    int nextId[1] = {1};

    // Act
    TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);

    // Assert
    ASSERT_EQ(2, root->getNumberOfChildren());
    EXPECT_EQ(3, nextId[0]);
    for ( int i = 0; i < 2; i++ ) {
        const TriangleElement *child = root->getChild(i);
        EXPECT_EQ(i + 1, child->getId());
        EXPECT_NEAR(3.0, child->getArea(), TOLERANCE);
        EXPECT_TRUE(child->getParent() == root);
        EXPECT_TRUE(child->getMesh() == root->getMesh());
        EXPECT_DOUBLE_EQ(0.3, child->getRadiance().getB());
    }
}

TEST(TriangleSplitterTest, aSplitElementIsNotSplitAgain) {
    // Arrange
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0.5, 0);
    scene.buildMeshes();
    TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);
    int nextId[1] = {1};
    TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);
    const TriangleElement *child = root->getChild(0);

    // Act
    TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);

    // Assert
    EXPECT_EQ(3, nextId[0]);
    EXPECT_TRUE(child == root->getChild(0));
}

TEST(TriangleSplitterTest, aSegmentCutsTheElementAlongItsLineInThree) {
    // Arrange: the lines x = 1 of a triangle and of its clockwise mirror image,
    // near each of the ends so that both quadrilateral diagonals are used
    const double cuts[2] = {0.5, 2.0};
    for ( int c = 0; c < 2; c++ ) {
        GalerkinTestScene scene;
        scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(0, 3, 0), 0.5, 0);
        scene.buildMeshes();
        const PatchMesh *mesh = scene.getMeshes().get(0);
        TriangleElement *root = mesh->getRoot(0);
        java::ArrayList<DiscontinuitySegment> segments;
        segments.add(segment(mesh, cuts[c], 0.1, cuts[c], 0.4, DiscontinuitySegment::Type::VE, 1, 0));
        root->setSegments(segments, TOLERANCE);
        int nextId[1] = {1};

        // Act
        TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);

        // Assert
        EXPECT_EQ(3, root->getNumberOfChildren());
        EXPECT_NEAR(6.0, childrenArea(root), TOLERANCE);
        EXPECT_TRUE(isCutAt(root, cuts[c]));
        for ( int i = 0; i < 3; i++ ) {
            EXPECT_EQ(0, root->getChild(i)->getNumberOfSegments());
        }
    }
}

TEST(TriangleSplitterTest, aClockwiseElementIsCutToo) {
    // Arrange: an element given in the other order than the frame
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(0, 3, 0), 0.5, 0);
    scene.buildMeshes();
    PatchMesh *mesh = scene.getMeshes().get(0);
    const PatchFrame &frame = mesh->getFrame();
    TriangleElement element(
        50, mesh, nullptr, frame.toPlane(Vector3Dd(0, 0, 0)), frame.toPlane(Vector3Dd(0, 3, 0)),
        frame.toPlane(Vector3Dd(4, 0, 0)));
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(segment(mesh, 1, 0.1, 1, 0.4, DiscontinuitySegment::Type::EV, 1, 0));
    element.setSegments(segments, TOLERANCE);
    int nextId[1] = {51};

    // Act
    TriangleSplitter::split(&element, nextId, 0.0, TOLERANCE);

    // Assert
    EXPECT_EQ(3, element.getNumberOfChildren());
    EXPECT_NEAR(6.0, childrenArea(&element), TOLERANCE);
    EXPECT_TRUE(isCutAt(&element, 1.0));
}

TEST(TriangleSplitterTest, aSegmentThroughAVertexCutsTheElementInTwo) {
    // Arrange: from the apex to the middle of the base
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(1, 3, 0), 0.5, 0);
    scene.buildMeshes();
    const PatchMesh *mesh = scene.getMeshes().get(0);
    TriangleElement *root = mesh->getRoot(0);
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(segment(mesh, 1, 3, 1, 0, DiscontinuitySegment::Type::D0, 1, 0));
    root->setSegments(segments, TOLERANCE);
    int nextId[1] = {1};

    // Act
    TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);

    // Assert: x = 1 cuts it 1 to 3
    ASSERT_EQ(2, root->getNumberOfChildren());
    EXPECT_NEAR(6.0, childrenArea(root), TOLERANCE);
    EXPECT_NEAR(4.5, std::max(root->getChild(0)->getArea(), root->getChild(1)->getArea()), TOLERANCE);
    EXPECT_TRUE(isCutAt(root, 1.0));
}

TEST(TriangleSplitterTest, contactLinesGoFirstThenTheLowestLevelThenTheMostEvenCut) {
    // Arrange: the candidate lines of a triangle, from the least to the most
    // preferred one, each at its own x
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(-2, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.addTriangle(Vector3Dd(-2, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.addTriangle(Vector3Dd(-2, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.buildMeshes();
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(segment(scene.getMeshes().get(0), -0.8, 0.1, -0.8, 0.5, DiscontinuitySegment::Type::VE, 1, 0));
    segments.add(segment(scene.getMeshes().get(0), -0.1, 0.1, -0.1, 0.5, DiscontinuitySegment::Type::VE, 2, 1));
    int nextId[1] = {10};
    const double expected[3] = {-0.8, 0.4, 0.9};

    // Act / Assert: the lowest level; the most even cut of that level; a contact line
    for ( int i = 0; i < 3; i++ ) {
        if ( i == 1 ) {
            segments.add(segment(scene.getMeshes().get(0), 0.4, 0.1, 0.4, 0.5, DiscontinuitySegment::Type::EV, 1, 2));
        }
        if ( i == 2 ) {
            segments.add(segment(scene.getMeshes().get(0), 0.9, 0.1, 0.9, 0.5, DiscontinuitySegment::Type::D0, 3, 3));
        }
        TriangleElement *root = scene.getMeshes().get(i)->getRoot(0);
        root->setSegments(segments, TOLERANCE);
        TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);
        EXPECT_TRUE(isCutAt(root, expected[i]));
        EXPECT_NEAR(4.0, childrenArea(root), TOLERANCE);
    }
}

TEST(TriangleSplitterTest, aCutThatWouldLeaveATinyChildBecomesABisection) {
    // Arrange: a line that cuts off a corner of area 0.005
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(4, 0, 0), Vector3Dd(0, 4, 0), 0.5, 0);
    scene.buildMeshes();
    const PatchMesh *mesh = scene.getMeshes().get(0);
    TriangleElement *root = mesh->getRoot(0);
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(segment(mesh, 3.9, 0.01, 3.9, 0.05, DiscontinuitySegment::Type::VE, 1, 0));
    root->setSegments(segments, TOLERANCE);
    int nextId[1] = {1};

    // Act
    TriangleSplitter::split(root, nextId, 0.1, TOLERANCE);

    // Assert: two equal halves, one of which keeps the segment
    ASSERT_EQ(2, root->getNumberOfChildren());
    EXPECT_NEAR(4.0, root->getChild(0)->getArea(), TOLERANCE);
    EXPECT_EQ(1, root->getChild(0)->getNumberOfSegments() + root->getChild(1)->getNumberOfSegments());
}
