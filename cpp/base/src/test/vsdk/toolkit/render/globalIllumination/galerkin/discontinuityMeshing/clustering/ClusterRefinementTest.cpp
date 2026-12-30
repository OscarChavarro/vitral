#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"

/**
The sampled transport between clusters and the decision to refine a link.
*/
namespace {

const double EPSILON = 1.0e-6;

/** A pair of clusters of two faces each: two floors at z = 0 and two ceilings at the height, of radiance 1 */
void
twoClusters(GalerkinTestScene *scene, double height) {
    scene->addFloor(0, 0, 0, 1, 0.5, 0);
    scene->addFloor(1, 0, 0, 1, 0.5, 0);
    scene->addCeiling(0, 0, height, 1, 0, M_PI);
    scene->addCeiling(1, 0, height, 1, 0, M_PI);
    scene->groupFaces(2);
    scene->buildMeshes();
}

ClusterRefinement::Decision
decide(GalerkinTestScene *scene, const ClusterEndpoint &receiver, const ClusterEndpoint &source, double minimumArea,
       double threshold) {
    WorkerScratch scratch(scene->getVisibility());
    const ClusterPair pair(receiver, source);
    const ClusterLink link(pair, scene->getVisibility(), &scratch, EPSILON);
    return ClusterRefinement::decide(link.getPair(), link.getTransport(), minimumArea, threshold);
}

} // namespace

TEST(ClusterRefinementTest, farClustersExchangeAsTwoPoints) {
    // Arrange: 2 x 1 rectangles at distance 20: A / (pi d^2)
    GalerkinTestScene scene;
    twoClusters(&scene, 20);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    WorkerScratch scratch(scene.getVisibility());
    const ClusterPair pair(ClusterEndpoint(hierarchy.getRoot()->getChild(0)), ClusterEndpoint(hierarchy.getRoot()->getChild(1)));
    ClusterTransport transport;

    // Act
    transport.evaluate(pair, scene.getVisibility(), &scratch, EPSILON);

    // Assert
    const double expected = 2.0 / (M_PI * 400.0);
    EXPECT_NEAR(expected, transport.getFormFactor(), 0.01 * expected);
    EXPECT_LE(transport.getMinimumFactor(), transport.getFormFactor());
    EXPECT_GE(transport.getMaximumFactor(), transport.getFormFactor());
    EXPECT_FALSE(transport.hasCoincidentSamples());
    // Every source has radiance 1 and every receiver reflects a half
    EXPECT_NEAR(
        0.5 * (transport.getMaximumFactor() - transport.getMinimumFactor()), transport.estimateError(pair).getR(), 1.0e-15);
}

TEST(ClusterRefinementTest, theTransportIsZeroBackwardsAndThroughAnOccluder) {
    // Arrange: an occluder between the clusters that looks up
    GalerkinTestScene scene;
    twoClusters(&scene, 2);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    GalerkinTestScene blocked;
    blocked.addFloor(0, 0, 0, 1, 0.5, 0);
    blocked.addCeiling(0, 0, 2, 1, 0, M_PI);
    blocked.addFloor(-1, -1, 1, 3, 0, 0);
    blocked.buildMeshes();
    ClusterNode receiver(blocked.getMeshes().get(0));
    ClusterNode source(blocked.getMeshes().get(1));
    receiver.finish();
    source.finish();
    WorkerScratch scratch(scene.getVisibility());
    WorkerScratch blockedScratch(blocked.getVisibility());
    ClusterTransport side;
    ClusterTransport through;

    // Act: the two floors of the first scene, side by side
    side.evaluate(
        ClusterPair(ClusterEndpoint(hierarchy.getRoot()->getChild(0)->getChild(0)),
            ClusterEndpoint(hierarchy.getRoot()->getChild(0)->getChild(1))),
        scene.getVisibility(), &scratch, EPSILON);
    through.evaluate(
        ClusterPair(ClusterEndpoint(&receiver), ClusterEndpoint(&source)), blocked.getVisibility(), &blockedScratch, EPSILON);

    // Assert
    EXPECT_DOUBLE_EQ(0.0, side.getFormFactor());
    EXPECT_DOUBLE_EQ(0.0, through.getMaximumFactor());
    EXPECT_GT(blockedScratch.getShadowRays(), 0);
}

TEST(ClusterRefinementTest, clustersWithoutAreaExchangeNothing) {
    // Arrange
    GalerkinTestScene scene;
    twoClusters(&scene, 2);
    ClusterNode empty;
    empty.finish();
    empty.updateRadiance();
    ClusterNode face(scene.getMeshes().get(2));
    face.finish();

    // Act / Assert
    EXPECT_FALSE(empty.hasBoundingBox());
    EXPECT_DOUBLE_EQ(0.0, empty.getRadiance().getR());
    EXPECT_TRUE(decide(&scene, ClusterEndpoint(&empty), ClusterEndpoint(&face), 0.0, 0.0) == ClusterRefinement::Decision::KEEP);
    EXPECT_TRUE(decide(&scene, ClusterEndpoint(&face), ClusterEndpoint(&empty), 0.0, 0.0) == ClusterRefinement::Decision::KEEP);
}

TEST(ClusterRefinementTest, overlappingClustersAreSplitBeforeTheirErrorCounts) {
    // Arrange: a cluster with itself, and with a triangle of it
    GalerkinTestScene scene;
    twoClusters(&scene, 2);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    const ClusterEndpoint root(hierarchy.getRoot());
    const ClusterEndpoint triangle(scene.getMeshes().get(0)->getRoot(0));
    const double noError = 1.0e30;

    // Act / Assert
    EXPECT_TRUE(decide(&scene, root, root, 0.0, noError) == ClusterRefinement::Decision::SPLIT_RECEIVER);
    EXPECT_TRUE(decide(&scene, root, triangle, 0.0, noError) == ClusterRefinement::Decision::SPLIT_RECEIVER);
    EXPECT_TRUE(decide(&scene, triangle, root, 0.0, noError) == ClusterRefinement::Decision::SPLIT_SOURCE);
}

TEST(ClusterRefinementTest, aLinkOfLargeErrorIsSplitAtItsLargerEnd) {
    // Arrange: near clusters, with the form factor varying over the receiver
    GalerkinTestScene scene;
    twoClusters(&scene, 0.5);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    const ClusterEndpoint floors(hierarchy.getRoot()->getChild(0));
    const ClusterEndpoint ceilings(hierarchy.getRoot()->getChild(1));
    const ClusterEndpoint triangle(scene.getMeshes().get(0)->getRoot(0));
    const ClusterEndpoint sourceTriangle(scene.getMeshes().get(2)->getRoot(0));

    // Act / Assert
    EXPECT_TRUE(decide(&scene, floors, ceilings, 0.0, 1.0e30) == ClusterRefinement::Decision::KEEP);
    EXPECT_TRUE(decide(&scene, floors, ceilings, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_RECEIVER);
    EXPECT_TRUE(decide(&scene, triangle, ceilings, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_SOURCE);
    // A triangle under the minimum area is never split
    EXPECT_TRUE(decide(&scene, triangle, ceilings, 10.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_SOURCE);
    EXPECT_TRUE(decide(&scene, triangle, sourceTriangle, 10.0, 1.0e-9) == ClusterRefinement::Decision::KEEP);
}

TEST(ClusterRefinementTest, aLinkOverAShadowBoundaryIsSplitTowardsTriangles) {
    // Arrange: a source polygon on the ceilings and segments of it on the floors
    GalerkinTestScene scene;
    twoClusters(&scene, 0.5);
    scene.getMeshes().get(2)->setSourcePolygonIndex(0);
    scene.getMeshes().get(3)->setSourcePolygonIndex(0);
    for ( int i = 0; i < 2; i++ ) {
        PatchMesh *mesh = scene.getMeshes().get(i);
        java::ArrayList<DiscontinuitySegment> segments;
        segments.add(DiscontinuitySegment(
            mesh->getFrame().toPlane(Vector3Dd(i + 0.2, 0, 0)), mesh->getFrame().toPlane(Vector3Dd(i + 0.3, 1, 0)),
            DiscontinuitySegment::Type::VE, 1, 0, 0));
        mesh->getDiscontinuitiesForUpdate()->setSegments(segments);
        mesh->assignSegmentsToRoots();
    }
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    hierarchy.markDiscontinuities();
    const ClusterEndpoint floors(hierarchy.getRoot()->getChild(0));
    const ClusterEndpoint ceilings(hierarchy.getRoot()->getChild(1));
    const ClusterEndpoint triangle(scene.getMeshes().get(0)->getRoot(0));
    const ClusterEndpoint sourceTriangle(scene.getMeshes().get(2)->getRoot(0));

    // Act / Assert: the source first; then the receiver, although it is the smaller one
    EXPECT_TRUE(decide(&scene, floors, ceilings, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_SOURCE);
    EXPECT_TRUE(decide(&scene, triangle, ceilings, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_SOURCE);
    EXPECT_TRUE(decide(&scene, floors, sourceTriangle, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_RECEIVER);
    EXPECT_TRUE(decide(&scene, triangle, sourceTriangle, 0.0, 1.0e-6) == ClusterRefinement::Decision::SPLIT_RECEIVER);
    // Not when the source is on no polygon
    EXPECT_TRUE(decide(&scene, ceilings, floors, 0.0, 1.0e30) == ClusterRefinement::Decision::KEEP);
    EXPECT_TRUE(decide(&scene, sourceTriangle, triangle, 0.0, 1.0e30) == ClusterRefinement::Decision::KEEP);
}

TEST(ClusterRefinementTest, theRelinkedLinksAreMergedInOrder) {
    // Arrange
    GalerkinTestScene scene;
    twoClusters(&scene, 0.5);
    TriangleElement *receiver = scene.getMeshes().get(0)->getRoot(0);
    TriangleElement *source = scene.getMeshes().get(2)->getRoot(0);
    ClusterNode node(scene.getMeshes().get(3));
    node.finish();
    WorkerScratch scratch(scene.getVisibility());
    const ClusterLink kept(
        ClusterPair(ClusterEndpoint(&node), ClusterEndpoint(receiver)), scene.getVisibility(), &scratch, EPSILON);
    const ClusterLink added(
        ClusterPair(ClusterEndpoint(receiver), ClusterEndpoint(&node)), scene.getVisibility(), &scratch, EPSILON);
    TriangleLink *triangleLink = new TriangleLink(receiver, source, 0.2, 0.1, 0.3, 0.2, ShadowRegions::Visibility::VISIBLE);
    ClusterRelinkResult result;
    ClusterRelinkResult dropped;
    java::ArrayList<ClusterLink> output;
    const ClusterLink blank;

    // Act: what is not merged is released with its result
    result.addCluster(added);
    result.addTriangle(triangleLink);
    result.keep(&kept);
    result.mergeInto(&output);
    dropped.addTriangle(new TriangleLink(receiver, source, 0.2, 0.1, 0.3, 0.2, ShadowRegions::Visibility::VISIBLE));

    // Assert
    ASSERT_EQ(2, output.size());
    EXPECT_TRUE(output.get(0).getPair().getReceiver().getCluster() == &node);
    EXPECT_TRUE(output.get(1).getPair().getSource().getCluster() == &node);
    ASSERT_EQ(1, receiver->getNumberOfLinks());
    EXPECT_TRUE(receiver->getLink(0) == triangleLink);
    EXPECT_DOUBLE_EQ(0.0, blank.getTransport().getFormFactor());
}
