#include <cmath>
#include <map>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
Kurlander sweep: the 40 motifs x 4 operations (A-B, B-A, A n B, A u B) must
give a valid solid without inverted faces. Motifs 0, 1, 2, 5, 7, 10, 12, 14,
15, 21 and 23 also have their topology summaries pinned: the expected values
are those of the Java test, converted mechanically (its sorted lists are here
"value:times" groups), so both ports must give the same topology and bounds.
C++ counterpart of Java's `KurlanderMotif4OperationMatrixTest`, without the
matrix that its `main` prints.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;

const char* const OPERATION_NAMES[] = { "A-B", "B-A", "AiB", "A+B" };

struct ExpectedTopology {
    int motif;
    int operation;
    /// Shells, faces, edges, vertices, loops, faces with rings and V - E + F
    const char* counts;
    const char* facesPerShell;
    const char* loopsPerFace;
    const char* verticesPerLoop;
    long long minMaxMicrounits[6];
};

const ExpectedTopology EXPECTED[] = {
    { 0, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:160 5:4 6:2 9:4 16:2",
        { -1000000, -993462, 0, 1000000, 1000000, 1650000 } },
    { 0, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "3:4 4:16 5:4 7:4 10:2",
        { -190211, -1150000, 738197, 190211, -600000, 1100000 } },
    { 0, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "3:4 4:8 6:2 7:4",
        { -190211, -1000000, 738197, 190211, -874541, 1100000 } },
    { 0, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:8 9:4 10:2 16:2",
        { -1000000, -1150000, 0, 1000000, 1000000, 1650000 } },
    { 1, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:158 5:4 6:2 7:4 8:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 1, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "4:18 5:8 6:2 10:2",
        { -615818, -1135252, 488197, -53878, -481537, 850000 } },
    { 1, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "4:8 5:8 6:2",
        { -521999, -908753, 488197, -151400, -652765, 850000 } },
    { 1, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:4 6:2 7:4 8:2 10:2 16:2",
        { -1000000, -1135252, 0, 1000000, 1000000, 1650000 } },
    { 2, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:158 5:4 6:2 7:4 8:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 2, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "4:18 5:8 6:2 10:2",
        { -947673, -947673, 1238197, -289764, -289764, 1600000 } },
    { 2, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "4:8 5:8 6:2",
        { -740195, -740195, 1238197, -412942, -412942, 1600000 } },
    { 2, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:4 6:2 7:4 8:2 10:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 5, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:160 5:4 6:2 9:4 16:2",
        { -993462, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 5, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "3:4 4:16 5:4 7:4 10:2",
        { -1150000, -190211, 738197, -600000, 190211, 1100000 } },
    { 5, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "3:4 4:8 6:2 7:4",
        { -1000000, -190211, 738197, -874541, 190211, 1100000 } },
    { 5, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:8 9:4 10:2 16:2",
        { -1150000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 7, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:158 5:4 6:2 7:4 8:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 7, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "4:18 5:8 6:2 10:2",
        { -947673, 289764, 1238197, -289764, 947673, 1600000 } },
    { 7, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "4:8 5:8 6:2",
        { -740195, 412942, 1238197, -412942, 740195, 1600000 } },
    { 7, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:4 6:2 7:4 8:2 10:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 10, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:160 5:4 6:2 9:4 16:2",
        { -1000000, -1000000, 0, 1000000, 993462, 1650000 } },
    { 10, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "3:4 4:16 5:4 7:4 10:2",
        { -190211, 600000, 738197, 190211, 1150000, 1100000 } },
    { 10, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "3:4 4:8 6:2 7:4",
        { -190211, 874541, 738197, 190211, 1000000, 1100000 } },
    { 10, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:8 9:4 10:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1150000, 1650000 } },
    { 12, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:158 5:4 6:2 7:4 8:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 12, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "4:18 5:8 6:2 10:2",
        { 289764, 289764, 1238197, 947673, 947673, 1600000 } },
    { 12, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "4:8 5:8 6:2",
        { 412942, 412942, 1238197, 740195, 740195, 1600000 } },
    { 12, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:4 6:2 7:4 8:2 10:2 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 14, 0, "1 207 428 222 208 1 1",
        "207:1", "1:206 2:1",
        "3:36 4:158 6:4 7:4 8:4 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 14, 1, "2 30 74 48 30 0 4",
        "15:2", "1:30",
        "3:4 4:12 5:8 7:4 10:2",
        { 481537, 53878, 988197, 1135252, 615818, 1350000 } },
    { 14, 2, "1 18 44 28 18 0 2",
        "18:1", "1:18",
        "3:4 4:6 6:4 7:4",
        { 731016, 157215, 988197, 946509, 527814, 1350000 } },
    { 14, 3, "1 219 458 242 220 1 3",
        "219:1", "1:218 2:1",
        "3:36 4:164 5:8 7:4 8:4 10:2 16:2",
        { -1000000, -1000000, 0, 1135252, 1000000, 1650000 } },
    { 15, 0, "1 203 418 216 204 1 1",
        "203:1", "1:202 2:1",
        "3:32 4:160 5:4 6:2 9:4 16:2",
        { -1000000, -1000000, 0, 993462, 1000000, 1650000 } },
    { 15, 1, "2 30 72 46 30 0 4",
        "15:2", "1:30",
        "3:4 4:16 5:4 7:4 10:2",
        { 600000, -190211, 738197, 1150000, 190211, 1100000 } },
    { 15, 2, "1 18 42 26 18 0 2",
        "18:1", "1:18",
        "3:4 4:8 6:2 7:4",
        { 874541, -190211, 738197, 1000000, 190211, 1100000 } },
    { 15, 3, "1 215 448 236 216 1 3",
        "215:1", "1:214 2:1",
        "3:32 4:168 5:8 9:4 10:2 16:2",
        { -1000000, -1000000, 0, 1150000, 1000000, 1650000 } },
    { 21, 0, "1 229 498 270 230 1 1",
        "229:1", "1:228 2:1",
        "3:32 4:176 5:5 6:5 7:1 8:1 11:5 12:1 13:1 14:1 16:2",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 21, 1, "2 85 243 162 85 0 4",
        "37:1 48:1", "1:85",
        "4:60 5:12 6:2 7:4 12:1 14:1 16:1 18:1 24:1 30:1 32:1",
        { -150000, -1040000, 1250822, 150000, -490000, 1549178 } },
    { 21, 2, "1 40 114 76 40 0 2",
        "40:1", "1:40",
        "4:24 5:4 6:4 7:4 12:1 14:1 16:1 18:1",
        { -150000, -950108, 1250822, 55000, -748789, 1549178 } },
    { 21, 3, "1 274 627 356 275 1 3",
        "274:1", "1:273 2:1",
        "3:32 4:212 5:13 6:3 7:1 8:1 11:5 12:1 13:1 14:1 16:2 24:1 30:1 32:1",
        { -1000000, -1040000, 0, 1000000, 1000000, 1650000 } },
    { 23, 0, "1 229 498 270 230 1 1",
        "229:1", "1:228 2:1",
        "3:34 4:179 6:4 8:1 9:2 10:2 11:4 16:4",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
    { 23, 1, "2 85 243 162 85 0 4",
        "37:1 48:1", "1:85",
        "4:62 5:8 6:4 7:4 8:2 22:2 24:1 30:1 32:1",
        { -841457, -774282, 750822, -240416, -240416, 1049178 } },
    { 23, 2, "1 40 114 76 40 0 2",
        "40:1", "1:40",
        "4:27 6:4 7:4 8:3 22:2",
        { -780539, -732803, 750822, -591536, -528915, 1049178 } },
    { 23, 3, "1 274 627 356 275 1 3",
        "274:1", "1:273 2:1",
        "3:34 4:214 5:8 6:4 9:2 10:2 11:4 16:4 24:1 30:1 32:1",
        { -1000000, -1000000, 0, 1000000, 1000000, 1650000 } },
};

typedef std::map<int, int> Histogram;

std::string toText(const Histogram& histogram)
{
    std::string text;
    for ( const Histogram::value_type& entry : histogram ) {
        text += (text.empty() ? "" : " ") + std::to_string(entry.first) + ":" +
            std::to_string(entry.second);
    }
    return text;
}

SolidPtr executeOperation(int motif, int operation)
{
    SolidPair operands(
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(motif));
    switch ( operation ) {
      case 0: return operands.setOp(Modeler::SUBTRACT);
      case 1: return operands.swappedSetOp(Modeler::SUBTRACT);
      case 2: return operands.setOp(Modeler::INTERSECTION);
      default: return operands.setOp(Modeler::UNION);
    }
}

void expectTopology(const ExpectedTopology& expected, const SolidPtr& solid)
{
    PolyhedralBoundedSolidTopologySummary shared =
        PolyhedralBoundedSolidTopologySummary::from(solid.get());
    Histogram facesPerShell;
    Histogram loopsPerFace;
    Histogram verticesPerLoop;
    int loopCount = 0;
    int multiLoopFaceCount = 0;

    for ( int i = 0; i < shared.getShellCount(); i++ ) {
        facesPerShell[shared.getShells().get(i).getFaceCount()]++;
    }
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        int loops = face->getBoundariesList().size();
        loopsPerFace[loops]++;
        loopCount += loops;
        multiLoopFaceCount += loops > 1 ? 1 : 0;
        for ( int j = 0; j < loops; j++ ) {
            verticesPerLoop[face->getBoundariesList().get(j)->getHalfEdgesList().size()]++;
        }
    }
    int faces = solid->getPolygonsList().size();
    int edges = solid->getEdgesList().size();
    int vertices = solid->getVerticesList().size();
    std::string counts;
    for ( int count : { shared.getShellCount(), faces, edges, vertices,
              loopCount, multiLoopFaceCount, vertices - edges + faces } ) {
        counts += (counts.empty() ? "" : " ") + std::to_string(count);
    }

    EXPECT_EQ(expected.counts, counts);
    EXPECT_EQ(expected.facesPerShell, toText(facesPerShell));
    EXPECT_EQ(expected.loopsPerFace, toText(loopsPerFace));
    EXPECT_EQ(expected.verticesPerLoop, toText(verticesPerLoop));
    std::unique_ptr<double[]> minMax(solid->getMinMax());
    for ( int i = 0; i < 6; i++ ) {
        // As Java `Math.round`
        EXPECT_EQ(expected.minMaxMicrounits[i],
            (long long)std::floor(minMax[i] * 1000000.0 + 0.5)) << "bound " << i;
    }
}

void checkTopologyOfTheFourOperations(int motif)
{
    int checked = 0;
    for ( const ExpectedTopology& expected : EXPECTED ) {
        if ( expected.motif != motif ) {
            continue;
        }
        SCOPED_TRACE(OPERATION_NAMES[expected.operation]);

        // Action
        SolidPtr result = executeOperation(motif, expected.operation);

        // Assert
        ASSERT_NE(nullptr, result);
        expectTopology(expected, result);
        checked++;
    }
    EXPECT_EQ(4, checked);
}

class KurlanderMotifOperationsTest : public ::testing::TestWithParam<int>
{
};

}

/** For each motif, the 4 boolean operations give a right solid. */
TEST_P(KurlanderMotifOperationsTest, given_kurlanderBowlAndMotifN_when_allFourOps_then_allClassifyOK)
{
    for ( int operation = 0; operation < 4; operation++ ) {
        SCOPED_TRACE(OPERATION_NAMES[operation]);

        // Action
        SolidPtr result = executeOperation(GetParam(), operation);

        // Assert
        ASSERT_NE(nullptr, result);
        EXPECT_NE(0, result->getPolygonsList().size());
        EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
            result.get(), false));
        java::String message;
        EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator
            ::validateConsistentFaceOrientations(result.get(), &message))
            << message.c_str();
    }
}

INSTANTIATE_TEST_SUITE_P(KurlanderMotif4OperationMatrixTest,
    KurlanderMotifOperationsTest,
    ::testing::Range(0, CsgKurlanderBowlFixture::getSingleMotifCount()));

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif0_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(0);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif1_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(1);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif2_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(2);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif5_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(5);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif7_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(7);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif10_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(10);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif12_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(12);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif14_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(14);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif15_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(15);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif21_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(21);
}

TEST(KurlanderMotif4OperationMatrixTest, given_kurlanderBowlAndMotif23_when_allFourOps_then_topologyMatchesBaseline)
{
    checkTopologyOfTheFourOperations(23);
}
