#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"

/**
The clusters of the scene hierarchy: areas, bounds, radiances and the pairs of
the first links.
*/
namespace {

/** The room in three face sets of two faces, with an emitting ceiling of radiance 2 */
void
room(GalerkinTestScene *scene) {
    scene->addRoom(0.5, 0);
    scene->addCeiling(0.25, 0.25, 0.9, 0.5, 0.25, 2.0 * M_PI);
    scene->groupFaces(2);
    scene->buildMeshes();
}

/** The part of a face that an endpoint covers */
double
part(const ClusterEndpoint &endpoint) {
    if ( endpoint.getCluster() != nullptr ) {
        return 1.0;
    }
    const PatchMesh *mesh = endpoint.getTriangle()->getMesh();
    return endpoint.getTriangle()->getArea() / (mesh->getRoot(0)->getArea() + mesh->getRoot(1)->getArea());
}

void
addPair(const ClusterPair &pair, double covered[49]) {
    for ( int r = pair.getReceiver().getFirstFace(); r <= pair.getReceiver().getLastFace(); r++ ) {
        for ( int s = pair.getSource().getFirstFace(); s <= pair.getSource().getLastFace(); s++ ) {
            covered[7 * r + s] += part(pair.getReceiver()) * part(pair.getSource());
        }
    }
}

} // namespace

TEST(ClusterHierarchyTest, theTreeHoldsEveryFaceOnce) {
    // Arrange
    GalerkinTestScene scene;
    room(&scene);

    // Act
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());

    // Assert: the root, 3 pairs of 2 faces and the last face
    const ClusterNode *root = hierarchy.getRoot();
    EXPECT_EQ(11, hierarchy.getNumberOfClusters());
    EXPECT_EQ(4, root->getNumberOfChildren());
    EXPECT_EQ(0, root->getFirstFace());
    EXPECT_EQ(6, root->getLastFace());
    EXPECT_NEAR(6.25, root->getArea(), 1.0e-12);
    EXPECT_TRUE(root->hasBoundingBox());
    EXPECT_NEAR(0.0, root->getMinimum().distance(Vector3Dd(0, 0, 0)), 1.0e-12);
    EXPECT_NEAR(0.0, root->getMaximum().distance(Vector3Dd(1, 1, 1)), 1.0e-12);
    EXPECT_NEAR(0.5, root->getMaximumReflectance().getR(), 1.0e-12);
    EXPECT_EQ(4, root->getNumberOfSamples());
    EXPECT_TRUE(root->getMesh() == nullptr);
    const ClusterNode *leaf = root->getChild(0)->getChild(1);
    EXPECT_TRUE(leaf->getMesh() == scene.getMeshes().get(1));
    EXPECT_TRUE(leaf->getParent() == root->getChild(0));
    EXPECT_TRUE(scene.getMeshes().get(1)->getClusterNode() == leaf);
    EXPECT_EQ(3, leaf->getId());
    // The samples are taken along the area: one per quarter
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(static_cast<int>(6.25 * (i + 0.5) / 4.0), root->getSample(i)->getMesh()->getFaceIndex());
    }
}

TEST(ClusterHierarchyTest, theRadianceOfAClusterIsTheAreaAverage) {
    // Arrange
    GalerkinTestScene scene;
    room(&scene);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    const ClusterNode *root = hierarchy.getRoot();
    EXPECT_NEAR(2.0 * 0.25 / 6.25, root->getRadiance().getR(), 1.0e-12);
    EXPECT_NEAR(0.0, root->getMinimumRadiance().getR(), 1.0e-12);
    EXPECT_NEAR(2.0, root->getMaximumRadiance().getR(), 1.0e-12);

    // Act: the floor split, with another radiance in one of its leaves
    TriangleElement *floor = scene.getMeshes().get(0)->getRoot(0);
    int nextId[1] = {100};
    TriangleSplitter::split(floor, nextId, 0.0, 1.0e-9);
    floor->getChild(0)->setRadiance(ColorRgb(5, 5, 5));
    floor->setRadiance(ColorRgb(1, 1, 1));
    hierarchy.updateRadiance();

    // Assert
    EXPECT_NEAR((2.0 * 0.25 + 1.0 * 0.5) / 6.25, root->getRadiance().getR(), 1.0e-12);
    EXPECT_NEAR(5.0, root->getMaximumRadiance().getR(), 1.0e-12);
}

TEST(ClusterHierarchyTest, whatAClusterReceivesReachesItsFaces) {
    // Arrange
    GalerkinTestScene scene;
    room(&scene);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    hierarchy.getRoot()->setReceivedRadiance(ColorRgb(1, 0, 0));
    hierarchy.getRoot()->getChild(1)->setReceivedRadiance(ColorRgb(0, 2, 0));
    hierarchy.getRoot()->getChild(1)->getChild(0)->setReceivedRadiance(ColorRgb(0, 0, 3));

    // Act
    hierarchy.pushReceived();

    // Assert: faces 2 and 3 are in the second cluster
    EXPECT_DOUBLE_EQ(1.0, hierarchy.getReceivedForFace(2).getR());
    EXPECT_DOUBLE_EQ(2.0, hierarchy.getReceivedForFace(2).getG());
    EXPECT_DOUBLE_EQ(3.0, hierarchy.getReceivedForFace(2).getB());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getReceivedForFace(3).getB());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getReceivedForFace(0).getG());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getReceivedForFace(-1).getR());
    EXPECT_DOUBLE_EQ(0.0, hierarchy.getReceivedForFace(7).getR());
    EXPECT_DOUBLE_EQ(2.0, hierarchy.getRoot()->getChild(1)->getReceivedRadiance().getG());
}

TEST(ClusterHierarchyTest, theDiscontinuityMarksGoUpToTheRoot) {
    // Arrange: segments on the face 2 and a source polygon on the face 6
    GalerkinTestScene scene;
    room(&scene);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(DiscontinuitySegment());
    scene.getMeshes().get(2)->getDiscontinuitiesForUpdate()->setSegments(segments);
    scene.getMeshes().get(6)->setSourcePolygonIndex(0);

    // Act
    hierarchy.markDiscontinuities();

    // Assert
    const ClusterNode *root = hierarchy.getRoot();
    EXPECT_TRUE(root->hasDiscontinuities() && root->containsSourcePolygon());
    EXPECT_TRUE(root->getChild(1)->hasDiscontinuities() && !root->getChild(1)->containsSourcePolygon());
    EXPECT_TRUE(!root->getChild(3)->hasDiscontinuities() && root->getChild(3)->containsSourcePolygon());
    EXPECT_FALSE(root->getChild(0)->hasDiscontinuities());
}

TEST(ClusterHierarchyTest, facesWithoutMeshAreLeftOut) {
    // Arrange: meshes only for the faces 1 and 4
    GalerkinTestScene scene;
    room(&scene);
    java::ArrayList<PatchMesh *> some;
    java::ArrayList<PatchMesh *> none;
    for ( int i = 0; i < 7; i++ ) {
        some.add(i == 1 || i == 4 ? scene.getMeshes().get(i) : nullptr);
        none.add(nullptr);
    }

    // Act
    ClusterHierarchy partial(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), some);
    ClusterHierarchy empty(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), none);
    ClusterHierarchy noClusters(&scene.getGeometries(), -1, some);

    // Assert
    EXPECT_EQ(3, partial.getNumberOfClusters());
    EXPECT_NEAR(2.0, partial.getRoot()->getArea(), 1.0e-12);
    EXPECT_TRUE(empty.getRoot() == nullptr);
    EXPECT_TRUE(noClusters.getRoot() == nullptr);
    noClusters.updateRadiance();
    noClusters.pushReceived();
    noClusters.markDiscontinuities();
    EXPECT_DOUBLE_EQ(0.0, noClusters.getReceivedForFace(1).getR());
}

TEST(ClusterHierarchyTest, theFirstPairsCoverEveryPairOfFacesOnce) {
    // Arrange
    GalerkinTestScene scene;
    room(&scene);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    java::ArrayList<ClusterPair> pairs;
    java::ArrayList<ClusterPair> none;
    none.add(ClusterPair());

    // Act
    ClusterPair::buildInitial(hierarchy.getRoot(), &pairs);
    ClusterPair::buildInitial(nullptr, &none);

    // Assert: no pair of a face with itself
    double covered[49];
    for ( int i = 0; i < 49; i++ ) {
        covered[i] = 0.0;
    }
    for ( int i = 0; i < pairs.size(); i++ ) {
        addPair(pairs.get(i), covered);
    }
    for ( int i = 0; i < 49; i++ ) {
        EXPECT_NEAR(i % 8 == 0 ? 0.0 : 1.0, covered[i], 1.0e-12);
    }
    EXPECT_EQ(0, none.size());
}

TEST(ClusterHierarchyTest, anEndpointIsAClusterOrATriangle) {
    // Arrange
    GalerkinTestScene scene;
    room(&scene);
    ClusterHierarchy hierarchy(&scene.getGeometries(), scene.getGeometries().getClusterRoot(), scene.getMeshes());
    ClusterNode *leaf = hierarchy.getRoot()->getChild(1)->getChild(0);
    TriangleElement *triangle = scene.getMeshes().get(2)->getRoot(1);
    int nextId[1] = {100};
    TriangleSplitter::split(triangle, nextId, 0.0, 1.0e-9);

    // Act
    const ClusterEndpoint empty;
    const ClusterEndpoint cluster(hierarchy.getRoot());
    const ClusterEndpoint face(leaf);
    const ClusterEndpoint element = face.getChild(1);

    // Assert
    EXPECT_TRUE(empty.getCluster() == nullptr && empty.getTriangle() == nullptr);
    EXPECT_EQ(4, cluster.getNumberOfChildren());
    EXPECT_TRUE(cluster.getChild(1).getCluster() == hierarchy.getRoot()->getChild(1));
    EXPECT_EQ(2, face.getNumberOfChildren());
    EXPECT_TRUE(element.getTriangle() == triangle);
    EXPECT_EQ(2, element.getFirstFace());
    EXPECT_EQ(2, element.getLastFace());
    EXPECT_EQ(2, element.getNumberOfChildren());
    EXPECT_TRUE(element.getChild(1).getTriangle() == triangle->getChild(1));
}
