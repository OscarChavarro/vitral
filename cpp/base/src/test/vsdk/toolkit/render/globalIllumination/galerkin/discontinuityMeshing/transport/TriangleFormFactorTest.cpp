#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The links between triangle elements: form factors against analytic values,
reciprocity and shadow rays.
*/
namespace {

const double EPSILON = 1.0e-6;

/** The sum of the form factors of the links from every root of a mesh to every root of another, by receiver area */
double
formFactorBetween(GalerkinTestScene *scene, int receiver, int source, bool withRegions, WorkerScratch *scratch) {
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT);
    const VisibilityClassifier classifier(withRegions);
    double sum = 0.0;
    double area = 0.0;
    for ( int i = 0; i < scene->getMeshes().get(receiver)->getNumberOfRoots(); i++ ) {
        TriangleElement *r = scene->getMeshes().get(receiver)->getRoot(i);
        area += r->getArea();
        for ( int j = 0; j < scene->getMeshes().get(source)->getNumberOfRoots(); j++ ) {
            TriangleLink *link = TriangleFormFactor::createLink(
                r, scene->getMeshes().get(source)->getRoot(j), rule, rule, classifier, scene->getVisibility(), scratch,
                EPSILON);
            if ( link != nullptr ) {
                sum += r->getArea() * link->getFormFactor();
                EXPECT_LE(link->getMinimumPointFormFactor(), link->getFormFactor());
                EXPECT_GE(link->getMaximumPointFormFactor(), link->getFormFactor());
            }
            delete link;
        }
    }
    return sum / area;
}

} // namespace

TEST(TriangleFormFactorTest, facingUnitSquaresAtDistanceOne) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, 1);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());

    // Act
    const double formFactor = formFactorBetween(&scene, 0, 1, false, &scratch);

    // Assert: 7 x 7 shadow rays per link, 4 links
    EXPECT_NEAR(GalerkinTestScene::parallelSquares(), formFactor, 1.0e-3);
    EXPECT_EQ(196, scratch.getShadowRays());
}

TEST(TriangleFormFactorTest, theFormFactorsAreReciprocal) {
    // Arrange: squares of side 1 and 2
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(-0.3, 0.2, 1.5, 2, 0, 1);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());

    // Act
    const double toLarge = formFactorBetween(&scene, 0, 1, false, &scratch);
    const double toSmall = formFactorBetween(&scene, 1, 0, false, &scratch);

    // Assert: A1 F12 = A2 F21
    EXPECT_GT(toLarge, 0.0);
    EXPECT_NEAR(1.0 * toLarge, 4.0 * toSmall, 1.0e-12);
}

TEST(TriangleFormFactorTest, aBlockedSourceGivesNoLink) {
    // Arrange: a square between that faces the source and hides it all
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, 1);
    scene.addFloor(-1, -1, 0.5, 3, 0, 0);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());

    // Act / Assert
    EXPECT_DOUBLE_EQ(0.0, formFactorBetween(&scene, 0, 1, false, &scratch));
}

TEST(TriangleFormFactorTest, aHalfBlockedSourceKeepsItsUnoccludedFormFactor) {
    // Arrange: an occluder over the half x < 0.5 of the receiver, just over it
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, 1);
    scene.addRectangle(Vector3Dd(-1, -1, 0.001), Vector3Dd(1.5, 0, 0), Vector3Dd(0, 3, 0), 0, 0);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT);
    const VisibilityClassifier classifier(false);

    // Act
    const TriangleLink *link = TriangleFormFactor::createLink(
        scene.getMeshes().get(0)->getRoot(0), scene.getMeshes().get(1)->getRoot(0), rule, rule, classifier,
        scene.getVisibility(), &scratch, EPSILON);

    // Assert
    ASSERT_TRUE(link != nullptr);
    EXPECT_DOUBLE_EQ(0.0, link->getMinimumPointFormFactor());
    EXPECT_GT(link->getVisibleFraction(), 0.0);
    EXPECT_LT(link->getVisibleFraction(), 1.0);
    EXPECT_NEAR(link->getFormFactor() / link->getUnoccludedFormFactor(), link->getVisibleFraction(), 1.0e-12);
    EXPECT_TRUE(link->getVisibility() == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(link->getReceiver() == scene.getMeshes().get(0)->getRoot(0));
    EXPECT_TRUE(link->getSource() == scene.getMeshes().get(1)->getRoot(0));
    delete link;
}

TEST(TriangleFormFactorTest, trustedLinksTraceNoRays) {
    // Arrange: a source of level 1 whose polygon has no regions on the receiver
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, 1);
    scene.buildMeshes();
    scene.getMeshes().get(1)->setSourceLevel(1);
    scene.getMeshes().get(1)->setSourcePolygonIndex(0);
    WorkerScratch scratch(scene.getVisibility());

    // Act
    const double formFactor = formFactorBetween(&scene, 0, 1, true, &scratch);

    // Assert
    EXPECT_NEAR(GalerkinTestScene::parallelSquares(), formFactor, 1.0e-3);
    EXPECT_EQ(0, scratch.getShadowRays());
}

TEST(TriangleFormFactorTest, facesThatLookAwayGiveNoLink) {
    // Arrange: both face up
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addFloor(0, 0, 1, 1, 0, 1);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());

    // Act / Assert
    EXPECT_DOUBLE_EQ(0.0, formFactorBetween(&scene, 0, 1, false, &scratch));
    EXPECT_DOUBLE_EQ(0.0, formFactorBetween(&scene, 1, 0, false, &scratch));
}

TEST(TriangleFormFactorTest, theFormFactorOfANearLargeSourceIsAtMostOne) {
    // Arrange: a source 100 times larger than its distance
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 0.01, 1, 0, 1);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT);
    const VisibilityClassifier classifier(false);

    // Act
    double largest = 0.0;
    for ( int j = 0; j < 2; j++ ) {
        const TriangleLink *link = TriangleFormFactor::createLink(
            scene.getMeshes().get(0)->getRoot(0), scene.getMeshes().get(1)->getRoot(j), rule, rule, classifier,
            scene.getVisibility(), &scratch, EPSILON);
        ASSERT_TRUE(link != nullptr);
        largest = std::max(largest, link->getMaximumPointFormFactor());
        EXPECT_NEAR(1.0, link->getVisibleFraction(), 1.0e-12);
        delete link;
    }

    // Assert
    EXPECT_DOUBLE_EQ(1.0, largest);
}

TEST(TriangleFormFactorTest, coincidentPointsSeeEachOther) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());
    const TriangleElement *element = scene.getMeshes().get(0)->getRoot(0);

    // Act / Assert
    EXPECT_TRUE(TriangleFormFactor::unoccluded(
        Vector3Dd(1, 1, 1), Vector3Dd(1, 1, 1), element, element, scene.getVisibility(), &scratch, EPSILON));
    EXPECT_EQ(0, scratch.getShadowRays());
}
