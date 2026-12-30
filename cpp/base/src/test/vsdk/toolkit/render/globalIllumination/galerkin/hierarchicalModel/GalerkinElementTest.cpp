#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinBasisType.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"

/**
The elements of a face and of a cluster: their basis, their regular
subdivision, their geometry, their links and the tables that hold them.
*/
namespace {

const double EPSILON = 1.0e-6;

/** The nodes and weights of the Gauss rule of 4 points in [0, 1], exact to degree 7 */
double
gaussNode(int i) {
    const double x = i == 0 || i == 3 ? 0.8611363115940526 : 0.3399810435848563;
    return 0.5 + (i < 2 ? -0.5 : 0.5) * x;
}

double
gaussWeight(int i) {
    return 0.5 * (i == 0 || i == 3 ? 0.3478548451374538 : 0.6521451548625461);
}

/** A triangle of index 0 and a parallelogram of index 1, bound to the solver */
void
twoFaces(GalerkinTestScene *scene, GalerkinSolver *solver, GalerkinBasisType basis) {
    scene->addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 3, 0), 0.5, M_PI);
    scene->addRectangle(Vector3Dd(0, 0, 1), Vector3Dd(2, 0, 0), Vector3Dd(1, 2, 0), 0.5, M_PI);
    scene->groupFaces(1);
    scene->bind(solver);
    solver->getState()->setBasisType(basis);
    solver->getState()->setClustered(1);
    solver->initialize();
}

/** Makes coefficient i of the element values[i] */
void
setCoefficients(GalerkinElement *element, const double values[10], int count) {
    for ( int i = 0; i < count; i++ ) {
        element->getRadiance()[i] = ColorRgb(values[i], 2.0 * values[i], 0);
    }
}

double
valueAt(GalerkinElement *element, double u, double v) {
    return GalerkinBasis::radianceAtPoint(element, element->getRadiance(), u, v).getR();
}

} // namespace

TEST(GalerkinElementTest, theBasisFunctionsAreOrthonormal) {
    // Arrange
    const GalerkinBasisType types[4] = {
        GalerkinBasisType::GALERKIN_CONSTANT, GalerkinBasisType::GALERKIN_LINEAR,
        GalerkinBasisType::GALERKIN_QUADRATIC, GalerkinBasisType::GALERKIN_CUBIC};
    const int sizes[4] = {1, 3, 6, 10};
    for ( int t = 0; t < 4; t++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        twoFaces(&scene, &solver, types[t]);
        EXPECT_EQ(sizes[t], GalerkinState::basisSizeOf(types[t]));
        EXPECT_EQ(sizes[t] * sizes[t], GalerkinState::coefficientsPerLink(types[t]));
        for ( int f = 0; f < 2; f++ ) {
            GalerkinElement *element = solver.getState()->topLevelElement(f);
            EXPECT_EQ(sizes[t], static_cast<int>(element->getBasisSize()));
            for ( int a = 0; a < sizes[t]; a++ ) {
                for ( int b = 0; b <= a; b++ ) {
                    // Act: the mean over the element of the product of two functions
                    double mean = 0.0;
                    for ( int i = 0; i < 4; i++ ) {
                        for ( int j = 0; j < 4; j++ ) {
                            const double u = gaussNode(i);
                            const double shrink = f == 0 ? 1.0 - u : 1.0;
                            const double v = gaussNode(j) * shrink;
                            double one[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                            double other[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                            one[a] = 1.0;
                            other[b] = 1.0;
                            setCoefficients(element, one, sizes[t]);
                            const double x = valueAt(element, u, v);
                            setCoefficients(element, other, sizes[t]);
                            const double y = valueAt(element, u, v);
                            mean += gaussWeight(i) * gaussWeight(j) * (f == 0 ? 2.0 * shrink : 1.0) * x * y;
                        }
                    }

                    // Assert
                    EXPECT_NEAR(a == b ? 1.0 : 0.0, mean, 1.0e-6);
                }
            }
        }
    }
}

TEST(GalerkinElementTest, pushToTheChildrenKeepsTheRadianceOfEveryPoint) {
    // Arrange: a polynomial of the basis is one of the basis of the children too
    const double values[10] = {5, 1, -2, 0.5, 0.25, -0.75, 0.1, 0.2, -0.3, 0.4};
    const GalerkinBasisType types[4] = {
        GalerkinBasisType::GALERKIN_CONSTANT, GalerkinBasisType::GALERKIN_LINEAR,
        GalerkinBasisType::GALERKIN_QUADRATIC, GalerkinBasisType::GALERKIN_CUBIC};
    for ( int t = 0; t < 4; t++ ) {
        GalerkinTestScene scene;
        GalerkinSolver solver;
        twoFaces(&scene, &solver, types[t]);
        for ( int f = 0; f < 2; f++ ) {
            GalerkinElement *element = solver.getState()->topLevelElement(f);
            element->regularSubDivide(EPSILON);
            setCoefficients(element, values, element->getBasisSize());
            for ( int c = 0; c < 4; c++ ) {
                GalerkinElement *child = element->getRegularSubElements()[c];

                // Act
                GalerkinBasis::push(element, element->getRadiance(), child, child->getRadiance(), EPSILON);

                // Assert
                for ( int i = 0; i < 4; i++ ) {
                    const Vector2Dd p(0.1 + 0.2 * i, 0.3 - 0.05 * i);
                    const Vector2Dd q = child->getTransformToParent()->transformPoint(p);
                    EXPECT_NEAR(valueAt(element, q.x(), q.y()), valueAt(child, p.x(), p.y()), 1.0e-6);
                }
            }
        }
    }
}

TEST(GalerkinElementTest, noCoefficientsAreNoRadiance) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    twoFaces(&scene, &solver, GalerkinBasisType::GALERKIN_LINEAR);

    // Act
    const ColorRgb radiance = GalerkinBasis::radianceAtPoint(solver.getState()->topLevelElement(0), nullptr, 0.2, 0.2);

    // Assert
    EXPECT_TRUE(radiance.isBlack());
}

TEST(GalerkinElementTest, aSubdividedElementIsFourQuartersOfIt) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    twoFaces(&scene, &solver, GalerkinBasisType::GALERKIN_LINEAR);
    const double areas[2] = {3.0, 4.0};
    for ( int f = 0; f < 2; f++ ) {
        GalerkinElement *element = solver.getState()->topLevelElement(f);
        const int before = GalerkinElement::getNumberOfSurfaceElements();

        // Act
        element->regularSubDivide(EPSILON);
        element->regularSubDivide(EPSILON);

        // Assert: the second call finds the element subdivided
        EXPECT_EQ(before + 4, GalerkinElement::getNumberOfSurfaceElements());
        EXPECT_NEAR(areas[f], element->getArea(), 1.0e-12);
        Vector3Dd middle(0, 0, 0);
        for ( int c = 0; c < 4; c++ ) {
            GalerkinElement *child = element->getRegularSubElements()[c];
            Vector3Dd corners[8];
            const int n = child->vertices(corners);
            ASSERT_EQ(f == 0 ? 3 : 4, n);
            const Vector3Dd edge = corners[1].subtract(corners[0]);
            const double half = f == 0 ? 0.5 : 1.0;
            EXPECT_NEAR(areas[f] / 4.0, child->getArea(), 1.0e-12);
            EXPECT_NEAR(areas[f] / 4.0, half * edge.crossProduct(corners[n - 1].subtract(corners[0])).z(), 1.0e-12);
            EXPECT_TRUE(child->getParent() == element);
            middle = middle.add(child->midPoint());

            // The leaf that holds the point (0.3, 0.2) of the child is the child
            const Vector2Dd inParent = child->getTransformToParent()->transformPoint(Vector2Dd(0.3, 0.2));
            double u = inParent.x();
            double v = inParent.y();
            EXPECT_TRUE(element->regularLeafAtPoint(&u, &v) == child);
            EXPECT_NEAR(0.3, u, 1.0e-12);
            EXPECT_NEAR(0.2, v, 1.0e-12);
        }
        // The centroid of the parts is the one of the whole
        EXPECT_NEAR(0.0, middle.multiply(0.25).distance(element->midPoint()), 1.0e-12);
    }
}

TEST(GalerkinElementTest, aClusterHasTheCornersOfItsBox) {
    Logger::setWithSystemExit(false); // A fatal error throws
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    twoFaces(&scene, &solver, GalerkinBasisType::GALERKIN_CONSTANT);
    GalerkinElement *cluster = solver.getState()->getTopCluster();

    // Act
    Vector3Dd corners[8];
    const int n = cluster->vertices(corners);

    // Assert: the box of the two faces is [0, 3] x [0, 3] x [0, 1]
    ASSERT_EQ(8, n);
    Vector3Dd sum(0, 0, 0);
    for ( int i = 0; i < 8; i++ ) {
        sum = sum.add(corners[i]);
        EXPECT_TRUE(corners[i].x() == 0.0 || corners[i].x() == 3.0);
        EXPECT_TRUE(corners[i].z() == 0.0 || corners[i].z() == 1.0);
        for ( int j = 0; j < i; j++ ) {
            EXPECT_GT(corners[i].distance(corners[j]), 0.5);
        }
    }
    EXPECT_NEAR(0.0, sum.multiply(0.125).distance(cluster->midPoint()), 1.0e-12);
    EXPECT_EQ(2, cluster->getNumberOfPatches());
    EXPECT_GE(GalerkinElement::getNumberOfClusters(), 1);
    EXPECT_ANY_THROW(cluster->regularSubDivide(EPSILON));
    Logger::setWithSystemExit(true);
}

TEST(GalerkinElementTest, theLinksAreCountedByTheKindOfTheirEnds) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    twoFaces(&scene, &solver, GalerkinBasisType::GALERKIN_CONSTANT);
    GalerkinState *state = solver.getState();
    GalerkinElement *cluster = state->getTopCluster();
    GalerkinElement *surface = state->topLevelElement(0);
    const int all = Interaction::getNumberOfInteractions();
    const int clusterToCluster = Interaction::getNumberOfClusterToClusterInteractions();
    const int clusterToSurface = Interaction::getNumberOfClusterToSurfaceInteractions();
    const int surfaceToCluster = Interaction::getNumberOfSurfaceToClusterInteractions();
    const int surfaceToSurface = Interaction::getNumberOfSurfaceToSurfaceInteractions();
    double k[1] = {0.25};

    // Act
    Interaction *links[4] = {
        Interaction::create(state, cluster, cluster, k, 0.5, 1, 1, 1, 255),
        Interaction::create(state, surface, cluster, k, 0.5, 1, 1, 1, 255),
        Interaction::create(state, cluster, surface, k, 0.5, 1, 1, 1, 255),
        Interaction::create(state, surface, surface, k, 0.5, 1, 1, 1, 255)};

    // Assert
    EXPECT_EQ(all + 4, Interaction::getNumberOfInteractions());
    EXPECT_EQ(clusterToCluster + 1, Interaction::getNumberOfClusterToClusterInteractions());
    EXPECT_EQ(clusterToSurface + 1, Interaction::getNumberOfClusterToSurfaceInteractions());
    EXPECT_EQ(surfaceToCluster + 1, Interaction::getNumberOfSurfaceToClusterInteractions());
    EXPECT_EQ(surfaceToSurface + 1, Interaction::getNumberOfSurfaceToSurfaceInteractions());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_DOUBLE_EQ(0.5, links[i]->getDeltaK());
        Interaction::interactionDestroy(links[i]);
    }
    EXPECT_EQ(all, Interaction::getNumberOfInteractions());
    EXPECT_EQ(surfaceToSurface, Interaction::getNumberOfSurfaceToSurfaceInteractions());
}

TEST(GalerkinElementTest, theBasisChangesOnlyWithoutElements) {
    Logger::setWithSystemExit(false); // A fatal error throws
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    twoFaces(&scene, &solver, GalerkinBasisType::GALERKIN_CONSTANT);
    solver.getState()->setBasisType(GalerkinBasisType::GALERKIN_LINEAR);

    // Act / Assert
    EXPECT_ANY_THROW(solver.getState()->prepareElements());
    solver.terminate();
    solver.destroyTopLevelElement(0);
    solver.destroyTopLevelElement(1);
    EXPECT_EQ(0, solver.getState()->getElements()->getNumberOfLiveElements());
    scene.bind(&solver);
    solver.initialize();
    EXPECT_EQ(3, solver.getState()->getElements()->getCoefficientsPerElement());
    EXPECT_NEAR(1.0, solver.getFaceRadiance(1).getR(), 1.0e-12);
    Logger::setWithSystemExit(true);
}

TEST(GalerkinElementTest, aHostCanCreateTheElementsInAnyOrder) {
    // Arrange
    GalerkinTestScene scene;
    GalerkinSolver solver;
    for ( int i = 0; i < 200; i++ ) {
        scene.addFloor(i, 0, 0, 1, 0.5, 0);
    }
    solver.setFaces(&scene.getFaces());

    // Act
    solver.createTopLevelElement(3);
    solver.createTopLevelElement(190);

    // Assert
    EXPECT_EQ(3, solver.getTopLevelElement(3)->getFaceIndex());
    EXPECT_EQ(190, solver.getTopLevelElement(190)->getFaceIndex());
    EXPECT_TRUE(solver.getTopLevelElement(100) == nullptr);
    EXPECT_NEAR(190.5, solver.getTopLevelElement(190)->midPoint().x(), 1.0e-12);
    EXPECT_TRUE(solver.getState()->clusterElement(0) == nullptr);
    EXPECT_TRUE(solver.getState()->clusterElement(-1) == nullptr);
}

TEST(GalerkinElementTest, aClearedTableTakesAnotherScene) {
    Logger::setWithSystemExit(false); // A fatal error throws
    // Arrange
    GalerkinFaceTable faces;
    GalerkinGeometryTable geometries;
    const Vector3Dd square[4] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), Vector3Dd(0, 1, 0)};
    const Vector3Dd triangle[3] = {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0)};
    for ( int i = 0; i < 3; i++ ) {
        faces.addFace(i, PlanarFace(4, square), ColorRgb(1, 1, 1), ColorRgb(2, 2, 2), true, 2 - i);
        geometries.addNode(GalerkinGeometryNodeKind::FACE_SET, true, faces.getBounds(i), i, i);
    }
    java::ArrayList<int> items;
    items.add(1);
    geometries.setItems(1, items);
    geometries.setClusterRoot(1);
    geometries.addToSceneWorld(2);
    EXPECT_EQ(3, geometries.getNumberOfNodes());
    EXPECT_EQ(1, geometries.getClusterWorld().size());
    EXPECT_ANY_THROW(geometries.setItems(1, items));

    // Act
    faces.clear();
    geometries.clear();

    // Assert
    EXPECT_EQ(0, faces.getNumberOfFaces());
    EXPECT_EQ(0, faces.getNumberOfOrderedFaces());
    EXPECT_EQ(0, geometries.getNumberOfNodes());
    EXPECT_EQ(-1, geometries.getClusterRoot());
    EXPECT_EQ(0, geometries.getClusterWorld().size());
    EXPECT_EQ(0, geometries.getSceneWorld().size());
    faces.addFace(0, PlanarFace(3, triangle), ColorRgb(), ColorRgb(), false, -1);
    EXPECT_EQ(1, faces.getNumberOfFaces());
    EXPECT_EQ(3, faces.getFace(0).getNumberOfVertices());
    EXPECT_FALSE(faces.isLightSource(0));
    EXPECT_EQ(-1, faces.getTwin(0));
    geometries.setClusterRoot(-1);
    EXPECT_EQ(0, geometries.getClusterWorld().size());
}
