#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"

/**
A triangle of the element tree of a patch: its points, its segments and links.
*/
namespace {

const double TOLERANCE = 1.0e-9;

} // namespace

TEST(TriangleElementTest, spacePointsAreAffineInTheParameters) {
    // Arrange
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(1, 0, 2), Vector3Dd(3, 0, 2), Vector3Dd(1, 5, 2), 0.5, 0);
    scene.buildMeshes();
    const TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);

    // Act
    const Vector3Dd p = root->spacePointAt(0.5, 0.2);
    const Vector3Dd centroid = root->getMesh()->getFrame().toSpace(root->getPlaneCentroid());

    // Assert
    EXPECT_NEAR(0.0, p.distance(Vector3Dd(2, 1, 2)), TOLERANCE);
    EXPECT_NEAR(0.0, centroid.distance(root->spacePointAt(1.0 / 3.0, 1.0 / 3.0)), TOLERANCE);
}

TEST(TriangleElementTest, leafAtFindsTheLeafThatHoldsThePoint) {
    // Arrange: three levels of bisection
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0), 0.5, 0);
    scene.buildMeshes();
    TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);
    const PatchFrame &frame = root->getMesh()->getFrame();
    int nextId[1] = {1};
    TriangleSplitter::split(root, nextId, 0.0, TOLERANCE);
    TriangleSplitter::split(root->getChild(0), nextId, 0.0, TOLERANCE);
    TriangleSplitter::split(root->getChild(1), nextId, 0.0, TOLERANCE);

    // Act / Assert
    for ( int i = 1; i < 10; i++ ) {
        for ( int j = 1; i + j < 10; j++ ) {
            const Vector2Dd point = frame.toPlane(Vector3Dd(0.1 * i, 0.1 * j, 0));
            const TriangleElement *leaf = root->leafAt(point, TOLERANCE);
            ASSERT_TRUE(leaf != nullptr);
            EXPECT_TRUE(leaf->isLeaf());
            EXPECT_TRUE(leaf->contains(point, TOLERANCE));
            EXPECT_NEAR(0.125, leaf->getArea(), TOLERANCE);
        }
    }
    EXPECT_TRUE(root->leafAt(frame.toPlane(Vector3Dd(0.9, 0.9, 0)), TOLERANCE) == nullptr);
}

TEST(TriangleElementTest, setSegmentsClipsThemAndDropsTheOnesOutsideOrOnTheBoundary) {
    // Arrange
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.buildMeshes();
    PatchMesh *mesh = scene.getMeshes().get(0);
    const PatchFrame &frame = mesh->getFrame();
    java::ArrayList<DiscontinuitySegment> segments;
    // Through the triangle, on its base, outside, and only through its corner
    segments.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(-1, 0.5, 0)), frame.toPlane(Vector3Dd(3, 0.5, 0)), DiscontinuitySegment::Type::VE, 1, 3, 7));
    segments.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(0.5, 0, 0)), frame.toPlane(Vector3Dd(1, 0, 0)), DiscontinuitySegment::Type::VE, 1, 4, 0));
    segments.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(5, 5, 0)), frame.toPlane(Vector3Dd(6, 5, 0)), DiscontinuitySegment::Type::VE, 1, 5, 0));
    segments.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(-1, 1, 0)), frame.toPlane(Vector3Dd(1, -1, 0)), DiscontinuitySegment::Type::VE, 1, 6, 0));

    // Act
    mesh->getDiscontinuitiesForUpdate()->setSegments(segments);
    mesh->assignSegmentsToRoots();

    // Assert: only the first, between x = 0 and x = 1.5
    const TriangleElement *root = mesh->getRoot(0);
    ASSERT_EQ(1, root->getNumberOfSegments());
    const DiscontinuitySegment &kept = root->getSegment(0);
    EXPECT_NEAR(0.0, frame.toSpace(kept.getStart()).distance(Vector3Dd(0, 0.5, 0)), TOLERANCE);
    EXPECT_NEAR(0.0, frame.toSpace(kept.getEnd()).distance(Vector3Dd(1.5, 0.5, 0)), TOLERANCE);
    EXPECT_EQ(7, kept.getGenerator());
    EXPECT_TRUE(root->hasSegmentsOf(3));
    EXPECT_FALSE(root->hasSegmentsOf(4));
}

TEST(TriangleElementTest, aContactLineIsRelevantForEverySource) {
    // Arrange
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 2, 0), 0.5, 0);
    scene.buildMeshes();
    const PatchFrame &frame = scene.getMeshes().get(0)->getFrame();
    java::ArrayList<DiscontinuitySegment> event;
    java::ArrayList<DiscontinuitySegment> contact;
    event.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(0.2, 0.5, 0)), frame.toPlane(Vector3Dd(1, 0.5, 0)), DiscontinuitySegment::Type::EV, 1, 3, 0));
    contact.add(DiscontinuitySegment(
        frame.toPlane(Vector3Dd(0.2, 0.5, 0)), frame.toPlane(Vector3Dd(1, 0.5, 0)), DiscontinuitySegment::Type::D0, 1, 3, 0));
    TriangleElement *withEvent = scene.getMeshes().get(0)->getRoot(0);
    TriangleElement *withContact = scene.getMeshes().get(1)->getRoot(0);

    // Act
    withEvent->setSegments(event, TOLERANCE);
    withContact->setSegments(contact, TOLERANCE);

    // Assert
    EXPECT_TRUE(withEvent->hasRelevantSegments(3));
    EXPECT_FALSE(withEvent->hasRelevantSegments(8));
    EXPECT_FALSE(withEvent->hasRelevantSegments(-1));
    EXPECT_TRUE(withContact->hasRelevantSegments(8));
    EXPECT_TRUE(withContact->hasRelevantSegments(-1));
}

TEST(TriangleElementTest, releaseLinksHandsThemOver) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);
    TriangleElement *other = scene.getMeshes().get(0)->getRoot(1);
    TriangleLink *link = new TriangleLink(root, other, 0.25, 0.1, 0.4, 0.5, ShadowRegions::Visibility::PARTIAL);
    root->addLink(link);
    root->setSplitRequested(true);
    java::ArrayList<TriangleLink *> taken;

    // Act
    EXPECT_EQ(1, root->getNumberOfLinks());
    EXPECT_TRUE(root->getLink(0) == link);
    root->releaseLinks(&taken);

    // Assert
    EXPECT_EQ(0, root->getNumberOfLinks());
    ASSERT_EQ(1, taken.size());
    EXPECT_TRUE(taken.get(0) == link);
    EXPECT_TRUE(root->isSplitRequested());
    EXPECT_FALSE(other->isSplitRequested());
    delete link;
}
