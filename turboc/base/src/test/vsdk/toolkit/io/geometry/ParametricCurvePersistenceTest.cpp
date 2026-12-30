#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/util/ArrayList.txx"
#include "org/w3c/dom/NodeList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"
#include "XmlTestDocuments.h"

static void addPoint(ParametricCurve* curve, int type, int count, const Vector3Dd* vectors)
{
    ArrayList<Vector3Dd> point;
    int i;
    for ( i = 0; i < count; i++ ) {
        point.add(vectors[i]);
    }
    curve->addPoint(point, type);
}

// A curve with a point of each number of vectors, and a break
static ParametricCurve* curve()
{
    ParametricCurve* curve = new ParametricCurve();
    curve->setApproximationSteps(20);
    Vector3Dd corner[1];
    corner[0] = Vector3Dd(0, 0, 0);
    addPoint(curve, ParametricCurve::CORNER, 1, corner);
    Vector3Dd quad[2];
    quad[0] = Vector3Dd(2, 0, 0);
    quad[1] = Vector3Dd(1, 2, 0);
    addPoint(curve, ParametricCurve::QUAD, 2, quad);
    addPoint(curve, ParametricCurve::BREAK, 0, NULL);
    Vector3Dd bezier[3];
    bezier[0] = Vector3Dd(0.1, -2.5, 1.0e-7);
    bezier[1] = Vector3Dd(1, 1, 1);
    bezier[2] = Vector3Dd(-3, 0.3, 4);
    addPoint(curve, ParametricCurve::BEZIER, 3, bezier);
    return curve;
}

static BOOLEAN sameCurve(ParametricCurve& read, ParametricCurve& expected)
{
    int i;
    long int j;
    if ( read.getApproximationSteps() != expected.getApproximationSteps() ||
         read.getPointSize() != expected.getPointSize() ) {
        return FALSE;
    }
    for ( i = 0; i < expected.getPointSize(); i++ ) {
        const ArrayList<Vector3Dd>& a = read.getPointVector(i);
        const ArrayList<Vector3Dd>& b = expected.getPointVector(i);
        if ( read.getPointType(i) != expected.getPointType(i) || a.size() != b.size() ) {
            return FALSE;
        }
        for ( j = 0; j < b.size(); j++ ) {
            if ( !(a.get(j) == b.get(j)) ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

TEST(ParametricCurvePersistenceTest, given_curve_when_writing_then_hasAPointElementWithTheVectorsOfEachPoint)
{
    // 1. Arrange
    XmlTestDocuments documents;
    Document* document = documents.newDocument();
    ParametricCurve* written = curve();

    // Action
    Element* element = ParametricCurvePersistence::toElement(written, document);
    document->appendChild(element);

    // Assert
    delete written;
    EXPECT_TRUE(element->getNodeName().equals("ParametricCurve"));
    EXPECT_TRUE(element->getAttribute("approximationSteps").equals("20"));
    NodeList points = element->getChildNodes();
    ASSERT_EQ(points.getLength(), 4);
    const char* types[4] = {"2", "3", "1", "5"};
    int counts[4] = {1, 2, 0, 3};
    const char* vectors[4][3] = {
        {"0.0 0.0 0.0", NULL, NULL},
        {"2.0 0.0 0.0", "1.0 2.0 0.0", NULL},
        {NULL, NULL, NULL},
        {"0.1 -2.5 1.0E-7", "1.0 1.0 1.0", "-3.0 0.3 4.0"}};
    int i;
    int j;
    for ( i = 0; i < 4; i++ ) {
        Element* point = (Element*)points.item(i);
        EXPECT_TRUE(point->getNodeName().equals("Point"));
        EXPECT_TRUE(point->getAttribute("type").equals(types[i]));
        NodeList children = point->getChildNodes();
        ASSERT_EQ(children.getLength(), counts[i]);
        for ( j = 0; j < counts[i]; j++ ) {
            EXPECT_TRUE(children.item(j)->getNodeName().equals("Vector3Dd"));
            EXPECT_TRUE(children.item(j)->getTextContent().equals(vectors[i][j]));
        }
    }
}

TEST(ParametricCurvePersistenceTest, given_elementJustWritten_when_reading_then_hasTheSameCurve)
{
    // 1. Arrange
    XmlTestDocuments documents;
    Document* document = documents.newDocument();
    ParametricCurve* written = curve();
    Element* element = ParametricCurvePersistence::toElement(written, document);
    document->appendChild(element);

    // Action
    ParametricCurve* read = ParametricCurvePersistence::nodeToParametricCurve(element);

    // Assert
    EXPECT_TRUE(sameCurve(*read, *written));
    delete read;
    delete written;
}

TEST(ParametricCurvePersistenceTest, given_indentedFile_when_reading_then_hasTheSameCurve)
{
    // 1. Arrange
    XmlTestDocuments documents;
    Document* document = documents.newDocument();
    ParametricCurve* written = curve();
    Element* element = documents.throughIndentedText(
        ParametricCurvePersistence::toElement(written, document), document);
    if ( element == NULL ) {
        delete written;
    }
    ASSERT_TRUE(element != NULL);

    // Action
    ParametricCurve* read = ParametricCurvePersistence::nodeToParametricCurve(element);

    // Assert
    EXPECT_TRUE(sameCurve(*read, *written));
    delete read;
    delete written;
}

TEST(ParametricCurvePersistenceTest, given_fileWithCommentsAndSpaces_when_reading_then_readsItsPoints)
{
    // 1. Arrange
    XmlTestDocuments documents;
    Element* element = documents.parse(
        "<ParametricCurve>\n"
        "  <!-- the first corner -->\n"
        "  <Point type=\" 2 \">\n"
        "    <Vector3Dd>\n      1  2\t3\n    </Vector3Dd>\n"
        "  </Point>\n"
        "  <Point type=\"2\"><Vector3Dd>4 5 6</Vector3Dd></Point>\n"
        "</ParametricCurve>\n");
    ASSERT_TRUE(element != NULL);

    // Action
    ParametricCurve* read = ParametricCurvePersistence::nodeToParametricCurve(element);

    // Assert
    ParametricCurve empty;
    EXPECT_EQ(read->getApproximationSteps(), empty.getApproximationSteps());
    EXPECT_EQ(read->getPointSize(), 2);
    if ( read->getPointSize() == 2 ) {
        EXPECT_EQ(read->getPointVector(0).size(), 1);
        EXPECT_TRUE(read->getPointVector(0).get(0) == Vector3Dd(1, 2, 3));
        EXPECT_EQ(read->getPointVector(1).size(), 1);
        EXPECT_TRUE(read->getPointVector(1).get(0) == Vector3Dd(4, 5, 6));
    }
    delete read;
}

TEST(ParametricCurvePersistenceTest, given_malformedCurve_when_reading_then_throwsXmlException)
{
    // 1. Arrange
    const char* texts[8] = {
        "<Curve/>",
        "<ParametricCurve approximationSteps=\"many\"/>",
        "<ParametricCurve><Point><Vector3Dd>1 2 3</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"x\"/></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 3 4</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 z</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd/></Point></ParametricCurve>"};
    int i;
    for ( i = 0; i < 8; i++ ) {
        XmlTestDocuments documents;
        Element* element = documents.parse(texts[i]);
        EXPECT_TRUE(element != NULL);

        // Action + Assert
        EXPECT_THROW(ParametricCurvePersistence::nodeToParametricCurve(element), XmlException);
    }
}

VITRAL_TEST_MAIN()
