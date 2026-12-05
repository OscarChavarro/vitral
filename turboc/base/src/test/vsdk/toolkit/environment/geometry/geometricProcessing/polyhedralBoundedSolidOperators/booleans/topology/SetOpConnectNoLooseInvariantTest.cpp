// C++ port of Java's SetOpConnectNoLooseInvariantTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

typedef PolyhedralBoundedSolidModeler Modeler;
typedef _PolyhedralBoundedSolidSetNullEdgesConnector Connector;

static ArrayList<PolyhedralBoundedSolid*>
createPair(const String& name)
{
    if ( name.equals("STACKED_BLOCKS") ) {
        return CsgSampleCorpusFixtures::createPair(STACKED_BLOCKS);
    }
    return SimpleTestGeometryLibrary::createTestObjectPairMANT1988_15_1();
}

static void
checkBaselinePair(const String& pairName, const String& opName, int op)
{
    // 1. Arrange
    ArrayList<PolyhedralBoundedSolid*> pair = createPair(pairName);
<<<<<<< Updated upstream:turboc/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpConnectNoLooseInvariantTest.cpp

    // Action
=======
>>>>>>> Stashed changes:turboc/base/src/test/set_op_connect_no_loose_invariant_tests.cpp
    PolyhedralBoundedSolid* result = Modeler::setOp(pair.get(0), pair.get(1), op,
        FALSE);

    int loose = Connector::getLastLooseEndCount();

    // Assert
    // Loose ends after Connect must be 0 per [MANT1988] Program 15.14
    printf("[%s + %s]\n", pairName.c_str(), opName.c_str());
    EXPECT_EQ(0, loose);
    delete result;
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

/**
Acceptance test for the setopconnect contract from [MANT1988] 15.7, Program
15.14: when it ends, every end of a null edge has been joined and none is
"loose". This invariant is the contract of the connect phase: it allows
setopfinish to use sonfa and sonfb as they are.
C++ port note: the Java parameterized test is a loop over its rows.
*/
TEST(SetOpConnectNoLooseInvariantTest, given_baselinePair_when_setopRuns_then_connectLeavesNoLooseEndpoints)
{
    // Action / Assert
    checkBaselinePair("MANT1988_15_1", "UNION", Modeler::UNION);
    checkBaselinePair("STACKED_BLOCKS", "UNION", Modeler::UNION);
    checkBaselinePair("STACKED_BLOCKS", "INTERSECTION", Modeler::INTERSECTION);
    checkBaselinePair("STACKED_BLOCKS", "SUBTRACT", Modeler::SUBTRACT);
    checkBaselinePair("MANT1988_15_1", "INTERSECTION", Modeler::INTERSECTION);
    checkBaselinePair("MANT1988_15_1", "SUBTRACT", Modeler::SUBTRACT);
}

VITRAL_TEST_MAIN()
