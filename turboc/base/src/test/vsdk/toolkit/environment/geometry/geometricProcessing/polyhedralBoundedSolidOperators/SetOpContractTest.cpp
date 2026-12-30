// C++ port of Java's SetOpContractTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzz.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralTestFailures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/RigidMotionInvarianceGate.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef PolyhedralBoundedSolidVolumeOracle::OrientedBox OrientedBox;
typedef PolyhedralBoundedSolidModeler Modeler;

static Matrix4x4d
translation(double x, double y, double z)
{
    return Oracle::translation(x, y, z);
}

static void
checkOperandsUnchanged(CsgSampleCorpus sample, int op)
{
    ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(sample);
    String beforeA = PolyhedralBoundedSolidTopologySummary::from(pair.get(0))
        .toString();
    String beforeB = PolyhedralBoundedSolidTopologySummary::from(pair.get(1))
        .toString();
    double volumeA = Oracle::solidVolume(pair.get(0));
    double volumeB = Oracle::solidVolume(pair.get(1));
    PolyhedralBoundedSolid* result = NULL;
    String failureName;
    String failureMessage;

    printf("%s op=%d\n", csgSampleCorpusName(sample), op);
    try {
        result = Modeler::setOp(pair.get(0), pair.get(1), op, FALSE, TRUE, FALSE);
    }
    // The contract holds after a failure as well.
    PBS_CATCH_OPERATION(failureName, failureMessage)
    delete result;

    EXPECT_TRUE(PolyhedralBoundedSolidTopologySummary::from(pair.get(0))
        .toString().equals(beforeA));
    EXPECT_TRUE(PolyhedralBoundedSolidTopologySummary::from(pair.get(1))
        .toString().equals(beforeB));
    EXPECT_EQ(volumeA, Oracle::solidVolume(pair.get(0)));
    EXPECT_EQ(volumeB, Oracle::solidVolume(pair.get(1)));
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

/**
C++ port note: the Java parameterized test over (sample, op) is a loop that
prints each row as "{sample} op={op}".
*/
TEST(SetOpContractTest, given_referencePair_when_setOp_then_operandsAreUnchanged)
{
    // 1. Arrange
    static const int ops[3] = { PolyhedralBoundedSolidModeler::UNION,
        PolyhedralBoundedSolidModeler::INTERSECTION,
        PolyhedralBoundedSolidModeler::SUBTRACT };
    int sampleIndex;
    int k;

    // Action / Assert
    for ( sampleIndex = 0; sampleIndex < CSG_SAMPLE_CORPUS_COUNT;
          sampleIndex++ ) {
        for ( k = 0; k < 3; k++ ) {
            checkOperandsUnchanged((CsgSampleCorpus)sampleIndex, ops[k]);
        }
    }
}

TEST(SetOpContractTest, given_operands_when_setOpDestructive_then_operandsAreConsumed)
{
    // 1. Arrange
    PolyhedralBoundedSolid* a = OrientedBox(2, 2, 2,
        translation(0, 0, 0)).toSolid();
    PolyhedralBoundedSolid* b = OrientedBox(2, 2, 2,
        translation(1, 1, 1)).toSolid();

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOpDestructive(a, b,
        Modeler::UNION, FALSE, TRUE, TRUE);

    // Assert
    EXPECT_NEAR(15.0, Oracle::solidVolume(result), 1.0e-9);
    // operand A after a destructive union
    EXPECT_GT(fabs(Oracle::solidVolume(a) - 8.0), 1.0e-9);
    delete result;
    delete a;
    delete b;
}

TEST(SetOpContractTest, given_sameSolidTwice_when_subtracting_then_resultIsTheEmptySolid)
{
    // 1. Arrange
    PolyhedralBoundedSolid* a = OrientedBox(1, 2, 3,
        translation(0.5, 0, 0)).toSolid();
    PolyhedralBoundedSolid* b = PolyhedralBoundedSolidStructuralCopy::copy(a);

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, Modeler::SUBTRACT);

    // Assert
    EXPECT_TRUE(Modeler::isEmptyResult(result));
    delete result;
    delete a;
    delete b;
}

static void
checkEmptyByDefinition(int op)
{
    PolyhedralBoundedSolid* a;
    if ( op == Modeler::SUBTRACT ) {
        a = OrientedBox(1, 1, 1, translation(0, 0, 0)).toSolid();
    }
    else {
        a = OrientedBox(1, 1, 1, translation(5, 0, 0)).toSolid();
    }
    PolyhedralBoundedSolid* b = OrientedBox(3, 3, 3,
        translation(0, 0, 0)).toSolid();

    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, op);

    printf("op=%d\n", op);
    EXPECT_TRUE(Modeler::isEmptyResult(result));
    delete result;
    delete a;
    delete b;
}

TEST(SetOpContractTest, given_disjointOrContainedOperands_when_emptyByDefinition_then_emptySolid)
{
    // Action / Assert
    checkEmptyByDefinition(Modeler::INTERSECTION);
    checkEmptyByDefinition(Modeler::SUBTRACT);
}

/**
The rotated cross pair used to come back as an empty solid without any
report (Stage D notes). Union and intersection give the solid; the
difference leaves two bars that touch only along an edge, a non-manifold
result that is rejected (policy of B-04).
*/
static void
checkRotatedCrossPair(int op)
{
    ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(CROSS_PAIR);
    Modeler::applyTransformation(pair.get(0), rigidMotionGenericRotation());
    Modeler::applyTransformation(pair.get(1), rigidMotionGenericRotation());

    printf("op=%d\n", op);
    if ( op == Modeler::SUBTRACT ) {
        EXPECT_THROW(Modeler::setOp(pair.get(0), pair.get(1), op, FALSE, TRUE,
            FALSE), NonManifoldBooleanResultException);
        PolyhedralBoundedSolidTestFixtures::dispose(pair);
        return;
    }
    PolyhedralBoundedSolid* result = Modeler::setOp(pair.get(0), pair.get(1), op,
        FALSE, TRUE, FALSE);
    // silent empty result
    EXPECT_FALSE(Modeler::isEmptyResult(result));
    String message;
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        result, &message));
    delete result;
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

TEST(SetOpContractTest, given_rotatedCrossPair_when_setOp_then_neverASilentEmptySolid)
{
    // Action / Assert
    checkRotatedCrossPair(Modeler::UNION);
    checkRotatedCrossPair(Modeler::INTERSECTION);
    checkRotatedCrossPair(Modeler::SUBTRACT);
}

/**
C++ port note: the class relations are checked by conversions to the base
classes (no RTTI on the legacy compilers), and the cause of a
SolidOperationFailedException is not kept by the port (its constructor
takes the cause only for the Java signature), so `hasCauseInstanceOf` is
not checked.
*/
TEST(SetOpContractTest, given_typedFailures_then_theyShareTheBaseAndStayIllegalState)
{
    // 1. Arrange
    NonManifoldBooleanResultException nonManifold("x");
    InvalidSolidResultException invalidResult("x");
    SolidOperationFailedException failed("x", RuntimeException("cause"));
    InvalidOperandException invalidOperand("x");
    const PolyhedralBoundedSolidOperationException* base;
    const IllegalStateException* illegalState;

    // Action / Assert
    base = &nonManifold;
    illegalState = &nonManifold;
    EXPECT_TRUE(base != NULL && illegalState != NULL);
    base = &invalidResult;
    EXPECT_TRUE(base != NULL);
    base = &failed;
    EXPECT_TRUE(base != NULL);
    base = &invalidOperand;
    EXPECT_TRUE(base != NULL);
}

/**
An operand that is not a valid boundary model stops the operation before
the pipeline runs: a cube with one vertex lifted has non-planar faces.
*/
TEST(SetOpContractTest, given_operandWithNonPlanarFaces_when_setOp_then_invalidOperand)
{
    // 1. Arrange
    PolyhedralBoundedSolid* warped = OrientedBox(1, 1, 1,
        translation(0, 0, 0)).toSolid();
    PolyhedralBoundedSolid* box = OrientedBox(1, 1, 1,
        translation(0.3, 0.2, 0.1)).toSolid();

    warped->getVerticesList().get(0)->setPosition(warped->getVerticesList().get(0)->getPosition().add(
            Vector3Dd(0.1, 0.2, 0.3)));

    // Action / Assert
    EXPECT_THROW(Modeler::setOp(warped, box, Modeler::UNION),
        InvalidOperandException);
    delete warped;
    delete box;
}

VITRAL_TEST_MAIN()
