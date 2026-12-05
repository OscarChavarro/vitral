#include <stdio.h>
#ifdef __TURBOC__
#include <io.h>
#else
#include <unistd.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/*
The diagnostic trace of the set operations only reads the solids: an
operation gives the same result with and without it.
C++ counterpart of Java's `SetOperationTraceTest`.
*/
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

static const char* const PIPELINE = "vsdk.setop.tracePipelineSummary";

/** Turns the trace on and captures the output while it lives. */
class EnabledTrace
{
public:
    EnabledTrace();
    ~EnabledTrace();

    /** Ends the capture. */
    String output();

private:
    FILE* file;
    int savedOutput;
};

EnabledTrace::EnabledTrace() : file(tmpfile()), savedOutput(-1)
{
    System::setProperty(PIPELINE, "true");
    if ( file != NULL ) {
        fflush(stdout);
        savedOutput = dup(fileno(stdout));
        dup2(fileno(file), fileno(stdout));
    }
}

EnabledTrace::~EnabledTrace()
{
    output();
    System::setProperty(PIPELINE, "false");
}

String EnabledTrace::output()
{
    char chunk[500];
    size_t length;
    String text;

    if ( file == NULL ) {
        return String("");
    }
    fflush(stdout);
    dup2(savedOutput, fileno(stdout));
    close(savedOutput);
    rewind(file);
    do {
        length = fread(chunk, 1, sizeof(chunk) - 1, file);
        chunk[length] = '\0';
        text = text + chunk;
    } while ( length > 0 );
    fclose(file);
    file = NULL;
    return text;
}

/** Releases the solids. */
static void expectSameSolid(PolyhedralBoundedSolid* traced,
    PolyhedralBoundedSolid* silent)
{
    EXPECT_TRUE(silent->toString().equals(traced->toString()));
    EXPECT_EQ(Oracle::solidVolume(silent), Oracle::solidVolume(traced));
    delete traced;
    delete silent;
}

/** C++ port note: the Java test parameterized over the pairs is a loop. */
TEST(SetOperationTraceTest, APairWithManyContactsTracedTheResultIsTheSame)
{
    int k;

    for ( k = 0; k < BooleanContactPairs::COUNT; k++ ) {
        // 1. Arrange
        BooleanContactPairs::Pair pair = BooleanContactPairs::get(k);
#ifdef VSDK_WITHOUT_EXCEPTIONS
        if ( pair.insideToleranceBand ) {
            // It can need a second attempt, which is made after a failure
            continue;
        }
#endif
        PolyhedralBoundedSolid* solidA = pair.shapeA.toSolid();
        PolyhedralBoundedSolid* solidB = pair.shapeB.toSolid();
        PolyhedralBoundedSolid* silent = pair.apply(solidA, solidB);
        EnabledTrace trace;

        // Action
        PolyhedralBoundedSolid* traced = pair.apply(solidA, solidB);

        // Assert
        String text = trace.output();
        EXPECT_TRUE(text.indexOf(String("[SetOpPipelineTrace] ")) >= 0);
        expectSameSolid(traced, silent);
        delete solidA;
        delete solidB;
    }
}

/** C++ port note: the Java test parameterized over the samples is a loop. */
TEST(SetOperationTraceTest, ASampleOfTheBookTracedTheResultIsTheSame)
{
    int k;

    for ( k = 0; k < CSG_SAMPLE_CORPUS_COUNT; k++ ) {
        // 1. Arrange
        CsgSampleCorpus sample = (CsgSampleCorpus)k;
        if ( sample == CROSS_PAIR ) {
            // Its difference is not manifold, so it is rejected
            continue;
        }
        ArrayList<PolyhedralBoundedSolid*> operands =
            CsgSampleCorpusFixtures::createPair(sample);
        PolyhedralBoundedSolid* silent = Modeler::setOp(operands.get(0),
            operands.get(1), Modeler::SUBTRACT);
        EnabledTrace trace;

        // Action
        PolyhedralBoundedSolid* traced = Modeler::setOp(operands.get(0),
            operands.get(1), Modeler::SUBTRACT);

        // Assert
        trace.output();
        expectSameSolid(traced, silent);
        PolyhedralBoundedSolidTestFixtures::dispose(operands);
    }
}

TEST(SetOperationTraceTest, OnlyTheEnabledTraceWrites)
{
    // 1. Arrange
    _SetOperationTrace::tracePipelineSummary("silent");
    EnabledTrace trace;

    // Action
    _SetOperationTrace::tracePipelineSummary("stages");

    // Assert
    String text = trace.output();
    EXPECT_STREQ("[SetOpPipelineTrace] stages\n", text.c_str());
}

VITRAL_TEST_MAIN()
