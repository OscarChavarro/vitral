#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/InitialLinker.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The initial links of a patch and the values a link keeps.
*/

TEST(InitialLinkerTest, everyRootIsLinkedToTheRootsItFaces) {
    // Arrange: a floor, a ceiling, and a floor behind the first one
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0, 1);
    scene.addFloor(0, 0, -1, 1, 0.5, 0);
    scene.buildMeshes();
    WorkerScratch scratch(scene.getVisibility());
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT);
    const VisibilityClassifier classifier(false);

    // Act
    InitialLinker::linkReceiver(
        scene.getMeshes().get(0), &scene.getMeshes(), rule, rule, classifier, scene.getVisibility(), &scratch, 1.0e-6);

    // Assert
    double sum = 0.0;
    for ( int i = 0; i < 2; i++ ) {
        const TriangleElement *root = scene.getMeshes().get(0)->getRoot(i);
        ASSERT_EQ(2, root->getNumberOfLinks());
        for ( int j = 0; j < 2; j++ ) {
            EXPECT_TRUE(root->getLink(j)->getReceiver() == root);
            EXPECT_TRUE(root->getLink(j)->getSource() == scene.getMeshes().get(1)->getRoot(j));
            sum += 0.5 * root->getLink(j)->getFormFactor();
        }
        EXPECT_EQ(0, scene.getMeshes().get(1)->getRoot(i)->getNumberOfLinks());
    }
    EXPECT_NEAR(GalerkinTestScene::parallelSquares(), sum, 1.0e-3);
}

TEST(InitialLinkerTest, theVisibleFractionIsBetweenZeroAndOne) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    TriangleElement *root = scene.getMeshes().get(0)->getRoot(0);

    // Act
    const TriangleLink half(root, root, 0.2, 0.1, 0.3, 0.4, ShadowRegions::Visibility::PARTIAL);
    const TriangleLink none(root, root, 0.2, 0.1, 0.3, 0.0, ShadowRegions::Visibility::PARTIAL);
    const TriangleLink over(root, root, 0.5, 0.1, 0.3, 0.4, ShadowRegions::Visibility::VISIBLE);

    // Assert
    EXPECT_DOUBLE_EQ(0.5, half.getVisibleFraction());
    EXPECT_DOUBLE_EQ(0.0, none.getVisibleFraction());
    EXPECT_DOUBLE_EQ(1.0, over.getVisibleFraction());
}
