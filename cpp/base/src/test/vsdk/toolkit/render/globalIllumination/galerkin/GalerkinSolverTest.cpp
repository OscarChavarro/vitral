#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"

namespace {

/** The form factor between two parallel, facing unit squares at distance 1 */
const double PARALLEL_SQUARES_FORM_FACTOR = 0.1998244;

class EmptyWorkspace final : public GalerkinVisibilityWorkspace {
  public:
    EmptyWorkspace() {}
};

/** Nothing blocks any ray: a scene without occluders */
class OpenVisibility final : public GalerkinVisibilityQuery {
  public:
    GalerkinVisibilityWorkspace *newWorkspace() const final { return new EmptyWorkspace(); }

    int anyFrontFaceHit(
        Ray * /*ray*/,
        double /*minimumDistance*/,
        double * /*maximumDistance*/,
        const GalerkinRayExclusions & /*exclusions*/,
        GalerkinVisibilityWorkspace * /*workspace*/) const final
    {
        return -1;
    }
};

/**
An application of the facade without any scene model of its own: face 0 is a
unit square on z = 0 facing up, with the given reflectance; face 1 a unit
square on z = 1 facing down that emits pi (radiance 1) and reflects nothing.
One face set node holds both: the cluster root and the scene hierarchy
*/
class ParallelSquares {
  private:
    GalerkinFaceTable faces;
    GalerkinGeometryTable geometries;
    OpenVisibility visibility;
    GalerkinSolver solver;

  public:
    ParallelSquares(double reflectance, bool clustered) : faces(), geometries(), visibility(), solver() {
        const Vector3Dd receiver[4] = {
            Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), Vector3Dd(0, 1, 0)
        };
        const Vector3Dd emitter[4] = {
            Vector3Dd(0, 0, 1), Vector3Dd(0, 1, 1), Vector3Dd(1, 1, 1), Vector3Dd(1, 0, 1)
        };
        const ColorRgb black(0.0, 0.0, 0.0);
        faces.addFace(0, PlanarFace(4, receiver), ColorRgb(reflectance, reflectance, reflectance), black, false, -1);
        faces.addFace(1, PlanarFace(4, emitter), black, ColorRgb(M_PI, M_PI, M_PI), true, -1);

        const int node = geometries.addNode(
            GalerkinGeometryNodeKind::FACE_SET, true,
            AxisAlignedBoundingBox(Vector3Dd(0, 0, 0), Vector3Dd(1, 1, 1)), 0, 1);
        java::ArrayList<int> items;
        items.add(0);
        items.add(1);
        geometries.setItems(node, items);
        geometries.setClusterRoot(node);
        geometries.addToSceneWorld(node);

        solver.getState()->setClustered(clustered);
        solver.setFaces(&faces);
        solver.setGeometries(&geometries);
        solver.setRadiometry(GalerkinRadiometry::fromFaces(faces));
        solver.setVisibility(&visibility, nullptr);
    }

    GalerkinSolver &getSolver() { return solver; }
    const GalerkinFaceTable &getFaces() const { return faces; }

    /** Iterates until the solve converges, at most the given number of iterations */
    void solve(int maximumIterations) {
        for ( int i = 0; i < maximumIterations && !solver.doStep(false, 1e-6); i++ ) {
        }
    }
};

}

TEST(GalerkinSolverTest, given_facesOnly_when_summarizing_then_radiometryFollowsTheFaces) {
    // 1. Arrange
    ParallelSquares scene(0.5, false);

    // Action
    const GalerkinRadiometry radiometry = GalerkinRadiometry::fromFaces(scene.getFaces());

    // Assert: (pi / (pi 2)) / (1 - 0.5 / 2) = 2 / 3
    EXPECT_NEAR(2.0, radiometry.getTotalArea(), 1e-12);
    EXPECT_NEAR(1.0, radiometry.getMaxSelfEmittedRadiance().getR(), 1e-12);
    EXPECT_NEAR(M_PI, radiometry.getMaxSelfEmittedPower().getG(), 1e-12);
    EXPECT_NEAR(2.0 / 3.0, radiometry.getEstimatedAverageRadiance().getB(), 1e-12);
}

TEST(GalerkinSolverTest, given_parallelSquares_when_solving_then_receiverReflectsFormFactorTimesEmission) {
    // 1. Arrange
    ParallelSquares scene(0.5, false);
    GalerkinSolver &solver = scene.getSolver();

    // Action
    solver.initialize();
    scene.solve(20);

    // Assert: L = rho F Le on the receiver; the emitter keeps its own radiance
    const double expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
    EXPECT_GT(solver.getIterationNumber(), 0);
    EXPECT_NEAR(expected, solver.getFaceRadiance(0).getR(), 0.02 * expected);
    EXPECT_NEAR(1.0, solver.getFaceRadiance(1).getR(), 1e-12);
    // The center of the receiver sees more of the emitter than its average point
    EXPECT_GT(solver.radianceAt(0, 0.5, 0.5).getR(), solver.getFaceRadiance(0).getR());
}

TEST(GalerkinSolverTest, given_clusters_when_solving_then_resultMatchesTheAnalyticValue) {
    // 1. Arrange
    ParallelSquares scene(0.5, true);
    GalerkinSolver &solver = scene.getSolver();

    // Action
    solver.initialize();
    scene.solve(20);

    // Assert
    const double expected = 0.5 * PARALLEL_SQUARES_FORM_FACTOR;
    EXPECT_NE(nullptr, solver.getTopCluster());
    EXPECT_NEAR(expected, solver.getFaceRadiance(0).getG(), 0.02 * expected);
}

TEST(GalerkinSolverTest, given_twoSolvers_when_interleavingIterations_then_eachKeepsItsOwnState) {
    // 1. Arrange: a solve alone, and the same solve interleaved with another one
    ParallelSquares alone(0.25, false);
    ParallelSquares brighter(0.5, false);
    ParallelSquares darker(0.25, false);
    alone.getSolver().initialize();
    for ( int i = 0; i < 10; i++ ) {
        alone.getSolver().doStep(false, 1e-6);
    }
    brighter.getSolver().initialize();
    darker.getSolver().initialize();

    // Action
    for ( int i = 0; i < 10; i++ ) {
        brighter.getSolver().doStep(false, 1e-6);
        darker.getSolver().doStep(false, 1e-6);
    }

    // Assert: the interleaved solve gives exactly the result of the solve alone
    EXPECT_EQ(alone.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
    EXPECT_EQ(alone.getSolver().radianceAt(0, 0.25, 0.75).getG(), darker.getSolver().radianceAt(0, 0.25, 0.75).getG());
    EXPECT_GT(brighter.getSolver().getFaceRadiance(0).getR(), darker.getSolver().getFaceRadiance(0).getR());
    EXPECT_EQ(10, brighter.getSolver().getIterationNumber());
    EXPECT_EQ(10, darker.getSolver().getIterationNumber());
}

TEST(GalerkinSolverTest, given_uninitializedSolver_when_stepping_then_reportsDone) {
    // 1. Arrange
    GalerkinSolver solver;

    // Action
    const bool done = solver.doStep(false, 1e-6);

    // Assert
    EXPECT_TRUE(done);
    EXPECT_LT(solver.getIterationNumber(), 0);
}
