#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralTestFailures.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Set operations on solids made of cells of one grid (`CellSolid`). Every
face, edge and vertex of one solid can lie on those of the other one, alone
or at the same time, which are the cases of [MANT1988] Sec. 15.5 and 15.6
with sectors on the surface of the other solid. Each operation must give the
exact volume, or be rejected when its result is not a manifold.
C++ counterpart of Java's `BooleanCellSolidsTest`.
*/
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

static const int OPERATIONS[3] = {
    PolyhedralBoundedSolidModeler::UNION,
    PolyhedralBoundedSolidModeler::INTERSECTION,
    PolyhedralBoundedSolidModeler::SUBTRACT
};

/** What an operation of two solids did. */
class CellOperation
{
public:
    /** Empty when there is a volume. */
    String failure;
    BOOLEAN nonManifold;
    double volume;

    CellOperation(const CellSolid& a, const Matrix4x4d& motionA,
        const CellSolid& b, const Matrix4x4d& motionB, int op);
};

CellOperation::CellOperation(const CellSolid& a, const Matrix4x4d& motionA,
    const CellSolid& b, const Matrix4x4d& motionB, int op) :
    nonManifold(FALSE), volume(0.0)
{
    PolyhedralBoundedSolid* solidA = a.toSolid(motionA);
    PolyhedralBoundedSolid* solidB = b.toSolid(motionB);
    PolyhedralBoundedSolid* result = NULL;
    String message;

    try {
        result = Modeler::setOp(solidA, solidB, op);
    }
    PBS_CATCH_THROWABLE(failure, message)
    if ( result != NULL ) {
        volume = Modeler::isEmptyResult(result) ? 0.0 :
            Oracle::solidVolume(result);
    }
    nonManifold = failure.equals("NonManifoldBooleanResultException");
    if ( failure.length() > 0 ) {
        failure = failure + ": " + message;
    }
    delete result;
    delete solidA;
    delete solidB;
}

/** Tells the problem, if the operation did not do what it must. */
static BOOLEAN isExact(const CellSolid& a, const CellSolid& b, int op,
    const Matrix4x4d& motion)
{
    CellSolid expected = a.combine(b, op);
    BOOLEAN exact;

#ifdef VSDK_WITHOUT_EXCEPTIONS
    if ( !expected.isManifold() ) {
        // The rejection would end the program
        return TRUE;
    }
#endif
    CellOperation operation(a, motion, b, motion, op);
    if ( operation.failure.length() > 0 ) {
        exact = operation.nonManifold && !expected.isManifold();
    }
    else {
        exact = fabs(operation.volume - expected.volume()) < 1.0e-9;
    }
    if ( !exact ) {
        printf("operation %d: volume %.17g instead of %d %s\n", op,
            operation.volume, expected.volume(), operation.failure.c_str());
    }
    return exact;
}

static void expectNoProblemInRandomCases(int seed, int count,
    const Matrix4x4d& motion)
{
    // 1. Arrange
    CellSolidCases cases(seed);
    int tried = 0;
    int i;
    int k;

    for ( i = 0; i < count; i++ ) {
        CellSolid a = cases.solid();
        CellSolid b = cases.solid();
        if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
             !b.isManifold() ) {
            continue;
        }
        for ( k = 0; k < 3; k++ ) {
            // Action
            BOOLEAN exact = isExact(a, b, OPERATIONS[k], motion);
            tried++;

            // Assert
            if ( !exact ) {
                printf("  in case %d\n", i);
            }
            EXPECT_TRUE(exact);
        }
    }
    EXPECT_GT(tried, 2 * count);
}

static void expectNoProblemInBothOrders(const CellSolid& a,
    const CellSolid& b)
{
    // 1. Arrange
    Matrix4x4d identity;
    int k;

    for ( k = 0; k < 3; k++ ) {
        // Action
        BOOLEAN direct = isExact(a, b, OPERATIONS[k], identity);
        BOOLEAN swapped = isExact(b, a, OPERATIONS[k], identity);

        // Assert
        EXPECT_TRUE(direct);
        EXPECT_TRUE(swapped);
    }
}

TEST(BooleanCellSolidsTest, RandomCellSolidsOperatedVolumesAreExact)
{
    expectNoProblemInRandomCases(1, 400, Matrix4x4d());
}

TEST(BooleanCellSolidsTest, TurnedRandomCellSolidsOperatedVolumesAreExact)
{
    expectNoProblemInRandomCases(2, 400,
        Oracle::rotation(0.7, 1.0, 2.0, -0.5));
}

// Pairs that the kernel failed with, before the exact neighborhoods

TEST(BooleanCellSolidsTest, SmallBoxInACornerOfAFlatOne)
{
    expectNoProblemInBothOrders(CellSolid::ofBox(0, 0, 0, 1, 1, 1),
        CellSolid::ofBox(0, 0, 0, 2, 2, 1));
}

TEST(BooleanCellSolidsTest, SmallBoxOverTheMiddleOfASide)
{
    expectNoProblemInBothOrders(CellSolid::ofBox(1, 1, 0, 2, 2, 1),
        CellSolid::ofBox(0, 0, 0, 3, 3, 1));
}

TEST(BooleanCellSolidsTest, DifferenceThatLeavesOneOfTwoBoxes)
{
    expectNoProblemInBothOrders(
        CellSolid::ofBox(2, 1, 1, 3, 2, 2).withBox(0, 2, 2, 1, 3, 3),
        CellSolid::ofBox(2, 1, 0, 3, 2, 3));
}

TEST(BooleanCellSolidsTest, EdgeContactInsideTheUnion)
{
    expectNoProblemInBothOrders(CellSolid::ofBox(0, 0, 1, 1, 2, 2),
        CellSolid::ofBox(1, 1, 0, 2, 2, 2).withBox(0, 0, 1, 1, 2, 2));
}

TEST(BooleanCellSolidsTest, StepAgainstACube)
{
    expectNoProblemInBothOrders(
        CellSolid::ofBox(0, 1, 0, 2, 2, 2).withBox(1, 0, 0, 2, 1, 1),
        CellSolid::ofBox(0, 0, 1, 1, 1, 2));
}

TEST(BooleanCellSolidsTest, TwoStepsThatFit)
{
    expectNoProblemInBothOrders(
        CellSolid::ofBox(1, 1, 0, 2, 2, 2).withBox(0, 0, 0, 2, 1, 1),
        CellSolid::ofBox(0, 1, 1, 2, 2, 2));
}

/*
The upper side has a column and a pit that touch at a corner, so its
boundary passes twice through that vertex. The strict validation used to
reject such a solid.
*/
TEST(BooleanCellSolidsTest, FaceWithAVertexTwiceInItsBoundaryResultIsStrict)
{
    // 1. Arrange
    Matrix4x4d identity;
    PolyhedralBoundedSolid* block =
        CellSolid::ofBox(0, 0, 0, 4, 4, 2).toSolid(identity);
    PolyhedralBoundedSolid* column =
        CellSolid::ofBox(1, 2, 2, 2, 3, 3).toSolid(identity);
    PolyhedralBoundedSolid* pit =
        CellSolid::ofBox(2, 1, 1, 3, 2, 2).toSolid(identity);

    // Action
    PolyhedralBoundedSolid* withColumn = Modeler::setOp(block, column,
        Modeler::UNION);
    PolyhedralBoundedSolid* result = Modeler::setOp(withColumn, pit,
        Modeler::SUBTRACT);

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        result));
    EXPECT_NEAR(32.0, Oracle::solidVolume(result), 1.0e-12);
    delete result;
    delete withColumn;
    delete pit;
    delete column;
    delete block;
}

TEST(BooleanCellSolidsTest, TurnedByTinyAnglesOperatedNoVolumeIsWrong)
{
#ifdef VSDK_WITHOUT_EXCEPTIONS
    // A failed operation, which this case allows, would end the program
    GTEST_SKIP();
#else
    // 1. Arrange
    CellSolidCases cases(3);
    int answered = 0;
    int failed = 0;
    int i;
    int k;

    for ( i = 0; i < 400; i++ ) {
        CellSolid a = cases.solid();
        CellSolid b = cases.solid();
        double angle = pow(10.0, -3 - i % 6);
        if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
             !b.isManifold() ) {
            continue;
        }
        for ( k = 0; k < 3; k++ ) {
            CellSolid expected = a.combine(b, OPERATIONS[k]);

            // Action
            CellOperation operation(a, Matrix4x4d(), b,
                Oracle::rotation(angle, 1.0, 1.0, 1.0), OPERATIONS[k]);

            // Assert
            if ( operation.nonManifold ) {
                // The turn can leave two parts in contact at an edge
                answered++;
            }
            else if ( operation.failure.length() > 0 ) {
                failed++;
            }
            else {
                // Area of the solids times the largest displacement
                answered++;
                EXPECT_LE(fabs(operation.volume - expected.volume()),
                    100.0 * 7.0 * angle + 0.02);
            }
        }
    }
    printf("%d answered, %d failed\n", answered, failed);
    EXPECT_LT(failed, answered / 20);
#endif
}

VITRAL_TEST_MAIN()
