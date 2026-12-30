package vsdk.toolkit.io.geometry;

import java.io.StringReader;
import java.io.StringWriter;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;
import org.junit.jupiter.api.Test;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NodeList;
import org.xml.sax.InputSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.io.XmlException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Writes curves as XML elements and reads them back. The documents are
namespace aware, as the ones of the scene editor.
*/
class ParametricCurvePersistenceTest
{
    static Document newDocument() throws Exception
    {
        DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
        factory.setNamespaceAware(true);
        return factory.newDocumentBuilder().newDocument();
    }

    static Element parse(String text) throws Exception
    {
        DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
        factory.setNamespaceAware(true);
        return factory.newDocumentBuilder().parse(
            new InputSource(new StringReader(text))).getDocumentElement();
    }

    /**
    The element written as an indented XML file, as the scene editor does,
    and parsed back.
    */
    static Element throughIndentedText(Element element, Document document)
        throws Exception
    {
        document.appendChild(element);
        Transformer transformer =
            TransformerFactory.newInstance().newTransformer();
        transformer.setOutputProperty(OutputKeys.INDENT, "yes");
        StringWriter text = new StringWriter();
        transformer.transform(new DOMSource(document), new StreamResult(text));
        assertThat(text.toString()).contains("\n");
        return parse(text.toString());
    }

    private static Vector3Dd[] at(Vector3Dd... p)
    {
        return p;
    }

    /// A curve with a point of each number of vectors, and a break
    private static ParametricCurve curve()
    {
        ParametricCurve curve = new ParametricCurve();
        curve.setApproximationSteps(20);
        curve.addPoint(at(new Vector3Dd(0, 0, 0)), ParametricCurve.CORNER);
        curve.addPoint(at(new Vector3Dd(2, 0, 0), new Vector3Dd(1, 2, 0)),
                       ParametricCurve.QUAD);
        curve.addPoint(null, ParametricCurve.BREAK);
        curve.addPoint(at(new Vector3Dd(0.1, -2.5, 1.0e-7),
                          new Vector3Dd(1, 1, 1),
                          new Vector3Dd(-3, 0.3, 4)),
                       ParametricCurve.BEZIER);
        return curve;
    }

    private static void assertSameCurve(ParametricCurve read,
                                        ParametricCurve expected)
    {
        assertThat(read.getApproximationSteps())
            .isEqualTo(expected.getApproximationSteps());
        assertThat(read.getTypes()).isEqualTo(expected.getTypes());
        assertThat(read.getPointSize()).isEqualTo(expected.getPointSize());
        for ( int i = 0; i < expected.getPointSize(); i++ ) {
            assertThat(read.getPoint(i)).as("point %d", i)
                .isEqualTo(expected.getPoint(i));
        }
    }

    @Test
    void given_curve_when_writing_then_hasAPointElementWithTheVectorsOfEachPoint()
        throws Exception
    {
        // 1. Arrange
        Document document = newDocument();

        // Action
        Element element = ParametricCurvePersistence.toElement(curve(),
                                                               document);

        // Assert
        assertThat(element.getNodeName()).isEqualTo("ParametricCurve");
        assertThat(element.getAttribute("approximationSteps")).isEqualTo("20");
        NodeList points = element.getChildNodes();
        assertThat(points.getLength()).isEqualTo(4);
        String[] types = {"2", "3", "1", "5"};
        String[][] vectors = {
            {"0.0 0.0 0.0"},
            {"2.0 0.0 0.0", "1.0 2.0 0.0"},
            {},
            {"0.1 -2.5 1.0E-7", "1.0 1.0 1.0", "-3.0 0.3 4.0"}};
        for ( int i = 0; i < 4; i++ ) {
            Element point = (Element)points.item(i);
            assertThat(point.getNodeName()).isEqualTo("Point");
            assertThat(point.getAttribute("type")).isEqualTo(types[i]);
            NodeList children = point.getChildNodes();
            assertThat(children.getLength()).isEqualTo(vectors[i].length);
            for ( int j = 0; j < vectors[i].length; j++ ) {
                assertThat(children.item(j).getNodeName())
                    .isEqualTo("Vector3Dd");
                assertThat(children.item(j).getTextContent())
                    .isEqualTo(vectors[i][j]);
            }
        }
    }

    @Test
    void given_elementJustWritten_when_reading_then_hasTheSameCurve()
        throws Exception
    {
        // 1. Arrange
        // Elements of createElement have no local name
        ParametricCurve curve = curve();
        Element element = ParametricCurvePersistence.toElement(curve,
                                                               newDocument());

        // Action
        ParametricCurve read =
            ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        assertSameCurve(read, curve);
    }

    @Test
    void given_indentedFile_when_reading_then_hasTheSameCurve()
        throws Exception
    {
        // 1. Arrange
        ParametricCurve curve = curve();
        Document document = newDocument();
        Element element = throughIndentedText(
            ParametricCurvePersistence.toElement(curve, document), document);

        // Action
        ParametricCurve read =
            ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        assertSameCurve(read, curve);
    }

    @Test
    void given_fileWithCommentsAndSpaces_when_reading_then_readsItsPoints()
        throws Exception
    {
        // 1. Arrange
        Element element = parse(
            "<ParametricCurve>\n" +
            "  <!-- the first corner -->\n" +
            "  <Point type=\" 2 \">\n" +
            "    <Vector3Dd>\n      1  2\t3\n    </Vector3Dd>\n" +
            "  </Point>\n" +
            "  <Point type=\"2\"><Vector3Dd>4 5 6</Vector3Dd></Point>\n" +
            "</ParametricCurve>\n");

        // Action
        ParametricCurve read =
            ParametricCurvePersistence.nodeToParametricCurve(element);

        // Assert
        assertThat(read.getApproximationSteps())
            .isEqualTo(new ParametricCurve().getApproximationSteps());
        assertThat(read.getPointSize()).isEqualTo(2);
        assertThat(read.getPoint(0)).containsExactly(new Vector3Dd(1, 2, 3));
        assertThat(read.getPoint(1)).containsExactly(new Vector3Dd(4, 5, 6));
    }

    @ParameterizedTest
    @ValueSource(strings = {
        "<Curve/>",
        "<ParametricCurve approximationSteps=\"many\"/>",
        "<ParametricCurve><Point><Vector3Dd>1 2 3</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"x\"/></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 3 4</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 z</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd/></Point></ParametricCurve>"})
    void given_malformedCurve_when_reading_then_throwsXmlException(String text)
        throws Exception
    {
        // 1. Arrange
        Element element = parse(text);

        // Action + Assert
        assertThatThrownBy(
            () -> ParametricCurvePersistence.nodeToParametricCurve(element))
            .isInstanceOf(XmlException.class);
    }
}
