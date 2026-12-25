#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.h"
#include "XmlTestDocuments.h"

static void addPoint(ParametricCurve* curve, const Vector3Dd& a, const Vector3Dd& b,
                     const Vector3Dd& c)
{
    ArrayList<Vector3Dd> point;
    point.add(a);
    point.add(b);
    point.add(c);
    curve->addPoint(point, ParametricCurve::HERMITE);
}

// The contour of the Ferguson patch created by the scene editor
static ParametricCurve* editorContour()
{
    ParametricCurve* contour = new ParametricCurve();
    addPoint(contour, Vector3Dd(0, 0, 0), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0));
    addPoint(contour, Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    addPoint(contour, Vector3Dd(1, 1, 0.4), Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0));
    addPoint(contour, Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0), Vector3Dd(0, -1, 0));
    return contour;
}

static ParametricBiCubicPatch* fergusonPatch()
{
    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    patch->buildFergusonPatch(editorContour());
    patch->setApproximationSteps(20);
    return patch;
}

// Deletes a patch that owns its contour, as the read ones.
static void deletePatch(ParametricBiCubicPatch* patch)
{
    delete patch->getContourCurve();
    delete patch;
}

static Vector3Dd evaluate(ParametricBiCubicPatch& patch, double s, double t)
{
    Vector3Dd p;
    patch.evaluate(p, s, t);
    return p;
}

TEST(ParametricBiCubicPatchPersistenceTest, given_fergusonPatch_when_writingAnIndentedFileAndReadingItBack_then_evaluatesTheSame)
{
    // 1. Arrange
    ParametricBiCubicPatch* written = fergusonPatch();
    XmlTestDocuments documents;
    Document* document = documents.newDocument();
    Element* element = documents.throughIndentedText(
        ParametricBiCubicPatchPersistence::toElement(written, document), document);
    if ( element == NULL ) {
        deletePatch(written);
    }
    ASSERT_TRUE(element != NULL);

    // Action
    ParametricBiCubicPatch* read =
        ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(element);

    // Assert
    EXPECT_EQ(read->getType(), (int)ParametricBiCubicPatch::FERGUSON);
    EXPECT_EQ(read->getApproximationSteps(), 20);
    EXPECT_EQ(read->getContourCurve()->getPointSize(), 4);
    int i;
    int j;
    for ( i = 0; i <= 4; i++ ) {
        for ( j = 0; j <= 4; j++ ) {
            EXPECT_TRUE(evaluate(*read, i / 4.0, j / 4.0) ==
                        evaluate(*written, i / 4.0, j / 4.0));
        }
    }
    deletePatch(read);
    deletePatch(written);
}

TEST(ParametricBiCubicPatchPersistenceTest, given_patch_when_writing_then_hasItsAttributesAndContour)
{
    // 1. Arrange
    ParametricBiCubicPatch* patch = fergusonPatch();
    XmlTestDocuments documents;
    Document* document = documents.newDocument();

    // Action
    Element* element = ParametricBiCubicPatchPersistence::toElement(patch, document);
    document->appendChild(element);

    // Assert
    deletePatch(patch);
    EXPECT_TRUE(element->getNodeName().equals("ParametricBiCubicPatch"));
    EXPECT_TRUE(element->getAttribute("type").equals("7"));
    EXPECT_TRUE(element->getAttribute("approximationSteps").equals("20"));
    EXPECT_EQ(element->getChildNodes().getLength(), 1);
    EXPECT_TRUE(element->getFirstChild()->getNodeName().equals("ParametricCurve"));
}

TEST(ParametricBiCubicPatchPersistenceTest, given_patchOfAnotherType_when_reading_then_setsItsContourAndType)
{
    // 1. Arrange
    XmlTestDocuments documents;
    Element* element = documents.parse(
        "<ParametricBiCubicPatch type=\"4\">\n"
        "  <ParametricCurve>\n"
        "    <Point type=\"2\"><Vector3Dd>1 2 3</Vector3Dd></Point>\n"
        "  </ParametricCurve>\n"
        "</ParametricBiCubicPatch>\n");
    ASSERT_TRUE(element != NULL);

    // Action
    ParametricBiCubicPatch* read =
        ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(element);

    // Assert
    ParametricBiCubicPatch empty;
    EXPECT_EQ(read->getType(), (int)ParametricCurve::HERMITE);
    EXPECT_EQ(read->getApproximationSteps(), empty.getApproximationSteps());
    EXPECT_EQ(read->getContourCurve()->getPointVector(0).size(), 1);
    EXPECT_TRUE(read->getContourCurve()->getPointVector(0).get(0) == Vector3Dd(1, 2, 3));
    deletePatch(read);
}

TEST(ParametricBiCubicPatchPersistenceTest, given_bezierPatch_when_writing_then_throwsXmlException)
{
    // 1. Arrange
    Vector3Dd points[4][4];
    int i;
    int j;
    for ( i = 0; i < 4; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            points[i][j] = Vector3Dd(i, j, 0);
        }
    }
    ParametricBiCubicPatch patch;
    patch.buildBezierPatch(points);
    XmlTestDocuments documents;

    // Action + Assert
    EXPECT_THROW(ParametricBiCubicPatchPersistence::toElement(&patch, documents.newDocument()),
                 XmlException);
}

TEST(ParametricBiCubicPatchPersistenceTest, given_malformedPatch_when_reading_then_throwsXmlException)
{
    // 1. Arrange
    const char* texts[8] = {
        "<ParametricCurve/>",
        "<ParametricBiCubicPatch><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\" approximationSteps=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"> </ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve>"
        "<Point type=\"4\"><Vector3Dd>0 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd></Point>"
        "<Point type=\"4\"><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd></Point>"
        "<Point type=\"4\"><Vector3Dd>1 1 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>-1 0 0</Vector3Dd></Point>"
        "<Point type=\"4\"><Vector3Dd>0 1 0</Vector3Dd></Point>"
        "</ParametricCurve></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"4\"><ParametricCurve><Point/></ParametricCurve></ParametricBiCubicPatch>"};
    int i;
    for ( i = 0; i < 8; i++ ) {
        XmlTestDocuments documents;
        Element* element = documents.parse(texts[i]);
        EXPECT_TRUE(element != NULL);

        // Action + Assert
        EXPECT_THROW(ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(element),
                     XmlException);
    }
}

VITRAL_TEST_MAIN()
