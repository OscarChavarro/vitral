#include <cmath>
#include <cstdio>

#include "SketchpadTestDrawing.h"

typedef SketchpadConstraintType T;

TEST(SketchpadSolverTest, given_carelessQuadrilateral_when_solved_then_itIsASquareNearIt)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    const int a = d.point(0.05, -0.02);
    const int b = d.point(1.1, 0.07);
    const int c = d.point(0.93, 1.05);
    const int e = d.point(-0.06, 0.88);
    d.line(a, b);
    d.line(b, c);
    d.line(c, e);
    d.line(e, a);
    d.constrain(T::LENGTH_RATIO, 2, a, b, b, c);
    d.constrain(T::LENGTH_RATIO, 2, b, c, c, e);
    d.constrain(T::LENGTH_RATIO, 2, c, e, e, a);
    d.constrain(T::PARALLEL_OR_PERPENDICULAR, 1, a, b, b, c);

    // Action
    d.solve();

    // Assert
    EXPECT_EQ(SketchpadSolveReport::SATISFIED, d.report.getStatus());
    EXPECT_NEAR(d.length(a, b), d.length(c, e), 1e-8);
    EXPECT_NEAR(d.length(a, c), d.length(b, e), 1e-7);
    EXPECT_NEAR(0.05, d.x(a), 0.2);
    EXPECT_NEAR(1.0, d.length(a, b), 0.15);
    printf("square: %s %d\n", d.report.getMethodName(), d.report.getIterations());
}

TEST(SketchpadSolverTest, given_chainOfConstraints_when_solved_then_onePassIsEnoughAndExact)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    int previous = d.point(0, 0);
    d.model.setFixed(previous, true);
    const int first = previous;
    for ( int i = 1; i < 40; i++ ) {
        const int next = d.point(i + 0.1 * (i % 3), 0.05 * i);
        d.constrain(T::FIXED_DISTANCE, 0, previous, next);
        d.constrain(T::HORIZONTAL_OR_VERTICAL, i % 2, previous, next);
        previous = next;
    }

    // Action
    d.solve();

    // Assert
    EXPECT_EQ(SketchpadSolveReport::ONE_PASS, d.report.getMethod());
    EXPECT_EQ(SketchpadSolveReport::SATISFIED, d.report.getStatus());
    EXPECT_LE(d.report.getMaximumResidual(), 1e-9);
    EXPECT_EQ(0.0, d.x(first));
}

TEST(SketchpadSolverTest, given_satisfiedDrawing_when_solved_then_nothingMoves)
{
    SketchpadTestDrawing d;
    const int a = d.point(0.25, 1);
    const int b = d.point(3, 1);
    d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, a, b);

    d.solve();

    EXPECT_EQ(SketchpadSolveReport::NOTHING_TO_DO, d.report.getMethod());
    EXPECT_EQ(0.25, d.x(a));
}

TEST(SketchpadSolverTest, given_impossibleTriangle_when_solved_then_itStaysAtTheLeastSquares)
{
    // 1. Arrange: sides 1, 1 and 3
    SketchpadTestDrawing d;
    const int a = d.point(0, 0);
    const int b = d.point(1, 0.1);
    const int c = d.point(2, 0);
    const int wab = d.constrain(T::FIXED_DISTANCE, 0, a, b);
    const int wbc = d.constrain(T::FIXED_DISTANCE, 0, b, c);
    const int wac = d.constrain(T::FIXED_DISTANCE, 0, a, c);
    d.model.get(wab)->setSnapshotLength(1);
    d.model.get(wbc)->setSnapshotLength(1);
    d.model.get(wac)->setSnapshotLength(3);

    // Action
    d.solve();

    // Assert: the error of 1 is shared by the three
    EXPECT_EQ(SketchpadSolveReport::LEAST_SQUARES, d.report.getStatus()) << d.report.getIterations();
    EXPECT_NEAR(1.0 / 3.0, d.report.getMaximumResidual(), 1e-5);
    EXPECT_NEAR(3 - 1.0 / 3.0, d.length(a, c), 1e-5);
    EXPECT_EQ(3, d.report.getWorstConstraints().size());
}

TEST(SketchpadSolverTest, given_redundantConstraints_when_solved_then_areAccepted)
{
    SketchpadTestDrawing d;
    const int a = d.point(0, 0);
    const int b = d.point(1, 0.1);
    const int c = d.point(2, -0.2);
    d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, a, b);
    d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, b, c);
    d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, a, c);
    d.constrain(T::COLLINEAR, 0, a, b, c);

    d.solve();

    EXPECT_EQ(SketchpadSolveReport::SATISFIED, d.report.getStatus());
    EXPECT_NEAR(d.y(a), d.y(c), 1e-8);
}

TEST(SketchpadSolverTest, given_oneWayCycleThatGrows_when_solved_then_isStoppedWithTheBestState)
{
    // 1. Arrange: each length must be 3 times the other
    SketchpadTestDrawing d;
    const int s1 = d.point(0, 0);
    const int e1 = d.point(1, 0);
    const int s2 = d.point(0, 1);
    const int e2 = d.point(1, 1);
    d.model.setFixed(s1, true);
    d.model.setFixed(s2, true);
    java::ArrayList<int> r1;
    r1.add(s1);
    r1.add(e1);
    r1.add(s2);
    r1.add(e2);
    java::ArrayList<int> r2;
    r2.add(s2);
    r2.add(e2);
    r2.add(s1);
    r2.add(e1);
    SketchpadTopologyEditor::createConstraint(d.model, d.picture, T::LENGTH_RATIO, r1, 4, 12, false);
    SketchpadTopologyEditor::createConstraint(d.model, d.picture, T::LENGTH_RATIO, r2, 4, 12, false);
    d.solver.getOptions().setAccelerated(false);

    // Action
    d.solve();

    // Assert
    EXPECT_EQ(SketchpadSolveReport::DIVERGENT, d.report.getStatus());
    EXPECT_LT(d.length(s1, e1), 100.0);
    EXPECT_TRUE(std::isfinite(d.x(e1)));
}

TEST(SketchpadSolverTest, given_peaucellierLinkage_when_driven_then_theObservedPointStaysOnALine)
{
    // 1. Arrange: arms 5 to the rhombus of side 3, crank 2 around (2, 0)
    SketchpadTestDrawing d;
    const int o = d.point(0, 0);
    const int q = d.point(2, 0);
    const int crank = d.point(2 + 2 * std::cos(0.2), 2 * std::sin(0.2));
    d.model.setFixed(o, true);
    d.model.setFixed(q, true);
    // The rhombus from the geometry: o, crank and observed are on a line
    const double ox = d.x(crank);
    const double oy = d.y(crank);
    const double r = std::sqrt(ox * ox + oy * oy);
    const double half = 0.5 * ((25.0 - 9.0) / r - r);
    const double middle = r + half;
    const double height = std::sqrt(9.0 - half * half);
    const double ux = ox / r;
    const double uy = oy / r;
    const int up = d.point(ux * middle - uy * height, uy * middle + ux * height);
    const int down = d.point(ux * middle + uy * height, uy * middle - ux * height);
    const int observed = d.point(ux * (r + 2 * half), uy * (r + 2 * half));
    d.constrain(T::FIXED_DISTANCE, 0, q, crank);
    d.constrain(T::FIXED_DISTANCE, 0, o, up);
    d.constrain(T::FIXED_DISTANCE, 0, o, down);
    d.constrain(T::FIXED_DISTANCE, 0, crank, up);
    d.constrain(T::FIXED_DISTANCE, 0, crank, down);
    d.constrain(T::FIXED_DISTANCE, 0, observed, up);
    d.constrain(T::FIXED_DISTANCE, 0, observed, down);
    const double lineX = d.x(observed);

    for ( int i = 1; i <= 40; i++ ) {
        // Action
        const double angle = 0.2 + 0.02 * i;
        d.model.get(crank)->setPosition(2 + 2 * std::cos(angle), 2 * std::sin(angle));
        d.solve(crank);

        // Assert
        ASSERT_EQ(SketchpadSolveReport::SATISFIED, d.report.getStatus()) << i;
        ASSERT_NEAR(lineX, d.x(observed), 1e-6) << i;
    }
    EXPECT_GT(std::abs(d.y(observed)), 1.0);
    printf("peaucellier: %s %d\n", d.report.getMethodName(), d.report.getIterations());
}

TEST(SketchpadSolverTest, given_trussUnderLoad_when_solved_then_membersReportTheirChange)
{
    // 1. Arrange: 6 bays; the joints of the ends of the lower chord are fixed
    // and one of the middle is pulled down
    SketchpadTestDrawing d;
    int low[7];
    int high[7];
    for ( int i = 0; i < 7; i++ ) {
        low[i] = d.point(i, 0);
        high[i] = d.point(i + 0.5, 0.9);
    }
    java::ArrayList<int> scalars;
    java::ArrayList<int> members;
    for ( int i = 0; i < 6; i++ ) {
        const int ends[][2] = {{low[i], low[i + 1]}, {low[i], high[i]}, {high[i], low[i + 1]}, {high[i], high[i + 1]}};
        for ( int j = 0; j < (i < 5 ? 4 : 3); j++ ) {
            d.line(ends[j][0], ends[j][1]);
            members.add(d.constrain(T::FIXED_DISTANCE, 0, ends[j][0], ends[j][1]));
            const int scalar = d.model.addScalar(d.picture, 0);
            d.constrain(T::DISTANCE_CHANGE, 0, scalar, ends[j][0], ends[j][1]);
            scalars.add(scalar);
        }
    }
    d.model.setFixed(low[0], true);
    d.model.setFixed(low[6], true);
    d.model.get(low[3])->setPosition(3, -0.05);

    // Action
    d.solve(low[3]);

    // Assert: the lower chord is longer, the upper one shorter
    EXPECT_NE(SketchpadSolveReport::DIVERGENT, d.report.getStatus());
    EXPECT_NE(SketchpadSolveReport::UNFINISHED, d.report.getStatus());
    printf("truss: %s %s %d %.1f ms\n", d.report.getMethodName(), d.report.getStatusName(), d.report.getIterations(),
        d.report.getMilliseconds());
    EXPECT_GT(d.model.get(scalars.get(8))->getValue(0), 0.0);
    EXPECT_LT(d.model.get(scalars.get(11))->getValue(0), 0.0);
    EXPECT_NEAR(d.length(low[2], low[3]) - 1.0, d.model.get(scalars.get(8))->getValue(0), 1e-6);
}
