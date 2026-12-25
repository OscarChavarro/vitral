// C++ port of Java's PolyhedralBoundedSolidStructuralCopyTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef PolyhedralBoundedSolidValidationEngine Validation;

static void
checkCorpusSolid(CsgSampleCorpus sample, int which)
{
    ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(sample);
    PolyhedralBoundedSolid* source = pair.get(which);
    String message;
    BOOLEAN sourceStrict = Validation::validateStrict(source, &message);

    PolyhedralBoundedSolid* copy =
        PolyhedralBoundedSolidStructuralCopy::copy(source);

    printf("%s/%c\n", csgSampleCorpusName(sample), which == 0 ? 'A' : 'B');
    EXPECT_TRUE(PolyhedralBoundedSolidTopologySummary::from(copy).toString().equals(PolyhedralBoundedSolidTopologySummary::from(source).toString()));
    EXPECT_EQ(Oracle::solidVolume(source), Oracle::solidVolume(copy));
    message = "";
    EXPECT_EQ(sourceStrict, Validation::validateStrict(copy, &message));
    EXPECT_EQ(source->getMaxVertexId(), copy->getMaxVertexId());
    EXPECT_EQ(source->getMaxFaceId(), copy->getMaxFaceId());
    long i;
    for ( i = 0; i < source->getVerticesList().size(); i++ ) {
        EXPECT_NE(source->getVerticesList().get(i),
            copy->getVerticesList().get(i));
        // C++ port note: the positions are values, so "not the same
        // object" is the distinct address of each vertex member
        EXPECT_NE(&source->getVerticesList().get(i)->getPosition(),
            &copy->getVerticesList().get(i)->getPosition());
        EXPECT_EQ(source->getVerticesList().get(i)->getId(),
            copy->getVerticesList().get(i)->getId());
    }
    for ( i = 0; i < source->getPolygonsList().size(); i++ ) {
        EXPECT_EQ(copy, copy->getPolygonsList().get(i)->getParentSolid());
    }
    delete copy;
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

/**
C++ port note: the Java parameterized test (one row per corpus sample and
operand, named "SAMPLE/A" or "SAMPLE/B") is a loop that prints each name.
*/
TEST(PolyhedralBoundedSolidStructuralCopyTest, given_corpusSolid_when_copied_then_copyIsEqualAndIndependent)
{
    // 1. Arrange
    int sampleIndex;

    // Action / Assert
    for ( sampleIndex = 0; sampleIndex < CSG_SAMPLE_CORPUS_COUNT;
          sampleIndex++ ) {
        checkCorpusSolid((CsgSampleCorpus)sampleIndex, 0);
        checkCorpusSolid((CsgSampleCorpus)sampleIndex, 1);
    }
}

TEST(PolyhedralBoundedSolidStructuralCopyTest, given_copy_when_sourceIsChanged_then_copyIsUntouched)
{
    // 1. Arrange
    ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(HOLLOW_BRICK);
    PolyhedralBoundedSolid* source = pair.get(0);
    PolyhedralBoundedSolid* copy =
        PolyhedralBoundedSolidStructuralCopy::copy(source);
    double volume = Oracle::solidVolume(copy);
    long faces = copy->getPolygonsList().size();
    long i;

    String message;

    // Action
    for ( i = 0; i < source->getVerticesList().size(); i++ ) {
        source->getVerticesList().get(i)->setPosition(source->getVerticesList()
            .get(i)->getPosition().multiply(3.0));
    }
    _PolyhedralBoundedSolidHalfEdge* broken = source->getPolygonsList()
        .get(0)->getBoundariesList().get(0)->getHalfEdgesList().get(0);
    _PolyhedralBoundedSolidVertex* keep = broken->getStartingVertex();
    broken->setStartingVertex(NULL);

    const BOOLEAN valid = Validation::validateStrict(copy, &message);

    // Assert
    EXPECT_EQ(volume, Oracle::solidVolume(copy));
    EXPECT_EQ(faces, copy->getPolygonsList().size());
    EXPECT_TRUE(valid);

    // C++ port note: the vertex is put back so the source can be deleted
    broken->setStartingVertex(keep);
    delete copy;
    PolyhedralBoundedSolidTestFixtures::dispose(pair);
}

TEST(PolyhedralBoundedSolidStructuralCopyTest, given_null_when_copied_then_null)
{
    // Action
    const PolyhedralBoundedSolid* copied = PolyhedralBoundedSolidStructuralCopy::copy(NULL);

    // Assert
    EXPECT_TRUE(copied == NULL);
}

VITRAL_TEST_MAIN()
