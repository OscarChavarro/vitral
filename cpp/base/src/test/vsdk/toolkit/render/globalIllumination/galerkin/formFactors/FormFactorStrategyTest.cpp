#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"

/**
The coupling coefficients of a link against analytic form factors, and the
links that carry no light.
*/
namespace {

const double EPSILON = 1.0e-6;

/** The form factor between two parallel unit squares that face each other at a distance */
double
parallelSquaresAt(double distance) {
    const double x = 1.0 / distance;
    const double s = 1.0 + x * x;
    return 2.0 / (M_PI * x * x) * (
        std::log(s / std::sqrt(s + x * x))
        + 2.0 * x * std::sqrt(s) * std::atan(x / std::sqrt(s))
        - 2.0 * x * std::atan(x));
}

/** Two unit squares that face each other at a distance, or, at distance 0, two that share an edge */
void
twoSquares(GalerkinTestScene *scene, GalerkinSolver *solver, double distance, GalerkinBasisType basis, double emittance) {
    scene->addFloor(0, 0, 0, 1, 0.5, emittance);
    if ( distance == 0.0 ) {
        scene->addRectangle(Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 0.5, emittance);
    } else {
        scene->addCeiling(0, 0, distance, 1, 0.5, emittance);
    }
    scene->groupFaces(1);
    scene->bind(solver);
    solver->getState()->setBasisType(basis);
    solver->getState()->setClustered(0);
    solver->getState()->setExactVisibility(0);
    solver->initialize();
}

/** The link that brings light from the face source to the face receiver; give it back with releaseWork */
Interaction *
linkOf(GalerkinSolver *solver, int receiver, int source, double epsilon) {
    GalerkinState *state = solver->getState();
    GalerkinElement *receiverElement = state->topLevelElement(receiver);
    GalerkinElement *sourceElement = state->topLevelElement(source);
    Interaction *link = Interaction::createWork(state);
    link->setReceiverElement(receiverElement);
    link->setSourceElement(sourceElement);
    link->setNumberOfBasisFunctionsOnReceiver(receiverElement->getBasisSize());
    link->setNumberOfBasisFunctionsOnSource(sourceElement->getBasisSize());
    FormFactorStrategy::computeAreaToAreaFormFactorVisibility(
        state->getVisibilityWorkspace(), state->getFormFactorWorkspace(), state->getSceneWorld(), true, false,
        link, state, epsilon);
    return link;
}

double
coefficient(const Interaction *link, int index) {
    return link->getK()[index];
    Logger::setWithSystemExit(true);
}

} // namespace

TEST(FormFactorStrategyTest, theCoefficientsAreTheAnalyticFormFactors) {
    // Arrange
    const GalerkinBasisType types[2] = {GalerkinBasisType::GALERKIN_CONSTANT, GalerkinBasisType::GALERKIN_CUBIC};
    EXPECT_NEAR(GalerkinTestScene::parallelSquares(), parallelSquaresAt(1.0), 1.0e-6);
    for ( int distance = 1; distance < 4; distance++ ) {
        for ( int t = 0; t < 2; t++ ) {
            GalerkinTestScene scene;
            GalerkinSolver solver;
            twoSquares(&scene, &solver, distance, types[t], M_PI);

            // Act: unit areas, so the coefficient is the form factor in both senses
            Interaction *there = linkOf(&solver, 0, 1, EPSILON);
            const double k = coefficient(there, 0);
            Interaction *back = linkOf(&solver, 1, 0, EPSILON);

            // Assert
            EXPECT_NEAR(parallelSquaresAt(distance), k, 0.002);
            EXPECT_NEAR(k, coefficient(back, 0), 0.002);
            EXPECT_EQ(255, there->getVisibility() & 255);
            Interaction::releaseWork(there);
            Interaction::releaseWork(back);
        }
    }
}

TEST(FormFactorStrategyTest, theErrorOfADarkSourceIsTheSpreadOfTheKernel) {
    // Arrange: without radiance in the source, the error is the one of a constant kernel
    double errors[2] = {0, 0};
    for ( int a = 0; a < 2; a++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        twoSquares(&scene, &solver, 1 - a, GalerkinBasisType::GALERKIN_LINEAR, 0);

        // Act
        Interaction *link = linkOf(&solver, 0, 1, EPSILON);
        errors[a] = link->getDeltaK();
        Interaction::releaseWork(link);
    }

    // Assert: between 0 and 1 as every form factor, and larger where the squares touch
    EXPECT_GT(errors[0], 0.0);
    EXPECT_GT(errors[1], errors[0]);
    EXPECT_LE(errors[1], 1.0);
}

TEST(FormFactorStrategyTest, anElementSendsNoLightToItself) {
    // Arrange
    const GalerkinBasisType types[2] = {GalerkinBasisType::GALERKIN_CONSTANT, GalerkinBasisType::GALERKIN_LINEAR};
    const int coefficients[2] = {1, 9};
    for ( int t = 0; t < 2; t++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        twoSquares(&scene, &solver, 1, types[t], M_PI);

        // Act
        Interaction *link = linkOf(&solver, 0, 0, EPSILON);

        // Assert
        for ( int i = 0; i < coefficients[t]; i++ ) {
            EXPECT_DOUBLE_EQ(0.0, coefficient(link, i));
        }
        EXPECT_DOUBLE_EQ(0.0, link->getDeltaK());
        EXPECT_EQ(0, static_cast<int>(link->getVisibility()));
        Interaction::releaseWork(link);
    }
}

TEST(FormFactorStrategyTest, nodesNearerThanTheToleranceDoNotInteract) {
    // Arrange: every point of a square is at less than 2 from every point of the
    // other one. The second time, the warnings are kept for later
    java::ArrayList<const GalerkinElement *> pairs;
    for ( int deferred = 0; deferred < 2; deferred++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        twoSquares(&scene, &solver, 1, GalerkinBasisType::GALERKIN_CONSTANT, M_PI);
        if ( deferred == 1 ) {
            solver.getState()->getFormFactorWorkspace()->setDeferredNodesTooClose(&pairs);
        }

        // Act
        Interaction *link = linkOf(&solver, 0, 1, 2.0);

        // Assert
        EXPECT_DOUBLE_EQ(0.0, coefficient(link, 0));
        EXPECT_EQ(0, static_cast<int>(link->getVisibility()));
        if ( deferred == 0 ) {
            EXPECT_EQ(0, pairs.size());
        } else {
            ASSERT_GE(pairs.size(), 2);
            EXPECT_TRUE(pairs.get(0) == solver.getTopLevelElement(0));
            EXPECT_TRUE(pairs.get(1) == solver.getTopLevelElement(1));
        }
        Interaction::releaseWork(link);
    }
}
