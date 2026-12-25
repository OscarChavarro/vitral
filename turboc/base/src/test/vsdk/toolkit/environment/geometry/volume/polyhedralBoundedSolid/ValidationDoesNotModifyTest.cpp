// C++ port of Java's ValidationDoesNotModifyTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpus.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PrismFixtures.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidValidationEngine Validation;

static String
str(long value)
{
    return Cpp98Support::toString(value);
}

/** Java `Double.doubleToLongBits`: the bytes of the double, in hex. */
static String
bitsOf(double value)
{
    unsigned char bytes[sizeof(double)];
    char text[2 * sizeof(double) + 1];
    unsigned i;

    memcpy(bytes, &value, sizeof(double));
    for ( i = 0; i < sizeof(double); i++ ) {
        sprintf(text + 2 * i, "%02x", (unsigned)bytes[i]);
    }
    return text;
}

static String
halfEdge(_PolyhedralBoundedSolidHalfEdge* he)
{
    if ( he == NULL ) {
        return "null";
    }
    return String("h") + str(he->getId());
}

/** Every list order, link, id and position of the solid, as text. */
static String
snapshot(PolyhedralBoundedSolid* solid)
{
    String text;
    long i;
    long j;
    long k;

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        text = text + "F" + str(face->getId());
        if ( face->getParentSolid() != solid ) {
            text = text + " foreign";
        }
        for ( j = 0; j < face->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(j);
            text = text + " L[start=" + halfEdge(loop->getBoundaryStartHalfEdge());
            if ( loop->getParentFace() != face ) {
                text = text + " foreign";
            }
            for ( k = 0; k < loop->getHalfEdgesList().size(); k++ ) {
                _PolyhedralBoundedSolidHalfEdge* he =
                    loop->getHalfEdgesList().get(k);
                text = text + " " + halfEdge(he);
                if ( he->getParentLoop() != loop ) {
                    text = text + "!";
                }
                text = text + "v";
                if ( he->getStartingVertex() == NULL ) {
                    text = text + "null";
                }
                else {
                    text = text + str(he->getStartingVertex()->getId());
                }
                text = text + "e";
                if ( he->getParentEdge() == NULL ) {
                    text = text + "null";
                }
                else {
                    text = text + str(he->getParentEdge()->getId());
                }
            }
            text = text + "]";
        }
        text = text + "\n";
    }
    for ( i = 0; i < solid->getEdgesList().size(); i++ ) {
        _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(i);
        text = text + "E" + str(edge->getId()) + " " + halfEdge(edge->getRightHalf()) +
            " " + halfEdge(edge->getLeftHalf()) + "\n";
    }
    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = solid->getVerticesList().get(i);
        text = text + "V" + str(v->getId()) + " " +
            halfEdge(v->getEmanatingHalfEdge()) + " " +
            bitsOf(v->getPosition().x()) + " " + bitsOf(v->getPosition().y()) + " " +
            bitsOf(v->getPosition().z()) + "\n";
    }
    text = text + "maxF=" + str(solid->getMaxFaceId()) + " maxV=" +
        str(solid->getMaxVertexId());
    return text;
}

static void
assertUntouched(const String& name, PolyhedralBoundedSolid* solid,
    PolyhedralBoundedSolid* other)
{
    String before = snapshot(solid);
    String otherBefore = snapshot(other);
    String message;

    printf("%s\n", name.c_str());
    Validation::validateIntermediate(solid, FALSE);
    // validateIntermediate
    EXPECT_TRUE(snapshot(solid).equals(before));
    Validation::validateStrict(solid);
    // validateStrict
    EXPECT_TRUE(snapshot(solid).equals(before));
    Validation::validateStrict(solid, &message);
    // validateStrict with message
    EXPECT_TRUE(snapshot(solid).equals(before));
    message = "";
    Validation::validateBooleanInputs(solid, other, &message);
    // validateBooleanInputs
    EXPECT_TRUE(snapshot(solid).equals(before));
    // validateBooleanInputs, other
    EXPECT_TRUE(snapshot(other).equals(otherBefore));
}

TEST(ValidationDoesNotModifyTest, given_validSolids_when_everyValidatorRuns_then_nothingChanges)
{
    // 1. Arrange
    int sampleIndex;

    // Action / Assert
    for ( sampleIndex = 0; sampleIndex < CSG_SAMPLE_CORPUS_COUNT;
          sampleIndex++ ) {
        CsgSampleCorpus sample = (CsgSampleCorpus)sampleIndex;
        ArrayList<PolyhedralBoundedSolid*> pair =
            CsgSampleCorpusFixtures::createPair(sample);
        assertUntouched(String(csgSampleCorpusName(sample)) + "/A", pair.get(0),
            pair.get(1));
        assertUntouched(String(csgSampleCorpusName(sample)) + "/B", pair.get(1),
            pair.get(0));
        PolyhedralBoundedSolidTestFixtures::dispose(pair);
    }
}

TEST(ValidationDoesNotModifyTest, given_booleanResult_when_everyValidatorRuns_then_nothingChanges)
{
    // 1. Arrange
    PolyhedralBoundedSolid* star = PrismFixtures::prism(
        PrismFixtures::regularPolygon(5, 1.0), 1.0);
    PolyhedralBoundedSolid* prism = PrismFixtures::prism(
        PrismFixtures::regularPolygon(9, 0.8), 1.2);
    Modeler::applyTransformation(prism,
        Oracle::translation(0.2, 0.1, 0.3)
            .multiply(Oracle::rotation(0.6, 1, 2, 3)));
    PolyhedralBoundedSolid* result = Modeler::setOp(star, prism,
        Modeler::SUBTRACT);

    // Action / Assert
    assertUntouched("prism - prism", result, star);
    delete star;
    delete prism;
    delete result;
}

/**
A vertex whose emanating half-edge was lost is reported as invalid and
left as it is; the explicit repair fixes it and says so.
*/
TEST(ValidationDoesNotModifyTest, given_brokenBackPointer_when_validated_then_reportedAndNotRepaired)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = PrismFixtures::prism(
        PrismFixtures::regularPolygon(6, 1.0), 1.0);
    _PolyhedralBoundedSolidVertex* vertex = solid->getVerticesList().get(3);
    vertex->setEmanatingHalfEdge(NULL);
    String broken = snapshot(solid);
    String message;

    // Action
    const BOOLEAN validIntermediate = Validation::validateIntermediate(solid, FALSE);
    const BOOLEAN validStrict = Validation::validateStrict(solid, &message);

    // Assert
    EXPECT_FALSE(validIntermediate);
    EXPECT_FALSE(validStrict);
    EXPECT_TRUE(vertex->getEmanatingHalfEdge() == NULL);
    EXPECT_TRUE(snapshot(solid).equals(broken));

    // Action
    PolyhedralBoundedSolidRepair::Report report =
        PolyhedralBoundedSolidRepair::remakeEmanatingHalfEdgeReferences(solid);

    // Assert
    EXPECT_EQ(1, report.getRelinkedVertices());
    EXPECT_EQ(0, report.getRemovedVertices());
    EXPECT_TRUE(vertex->getEmanatingHalfEdge() != NULL);

    // Action
    message = "";
    const BOOLEAN validAfterRepair = Validation::validateStrict(solid, &message);
    const BOOLEAN secondRepairIsClean = PolyhedralBoundedSolidRepair
        ::remakeEmanatingHalfEdgeReferences(solid).isClean();

    // Assert
    EXPECT_TRUE(validAfterRepair);
    EXPECT_TRUE(secondRepairIsClean);
    delete solid;
}

/**
validateBooleanInputs used to weld the coincident vertices it found.
Now an operand with an edge of zero length is reported and left alone.
*/
TEST(ValidationDoesNotModifyTest, given_coincidentVertices_when_booleanInputsAreValidated_then_reportedAndNotWelded)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = PrismFixtures::prism(
        PrismFixtures::regularPolygon(6, 1.0), 1.0);
    PolyhedralBoundedSolid* other = PrismFixtures::prism(
        PrismFixtures::regularPolygon(4, 1.0), 1.0);
    _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* he = edge->getRightHalf();
    PolyhedralBoundedSolidEulerOperators::lmev(solid, he,
        he->mirrorHalfEdge()->next(), solid->getMaxVertexId() + 1,
        he->getStartingVertex()->getPosition());
    String before = snapshot(solid);
    String message;

    // Action
    const BOOLEAN accepted = Validation::validateBooleanInputs(solid, other, &message);

    // Assert
    EXPECT_FALSE(accepted);

    EXPECT_TRUE(message.indexOf(String("coincident vertices")) >= 0);
    EXPECT_TRUE(snapshot(solid).equals(before));
    delete solid;
    delete other;
}

VITRAL_TEST_MAIN()
