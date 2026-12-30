package vsdk.toolkit.io.geometry;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;
import org.w3c.dom.Document;
import org.w3c.dom.Element;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.io.XmlException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.io.geometry.ParametricCurvePersistenceTest.newDocument;
import static vsdk.toolkit.io.geometry.ParametricCurvePersistenceTest.parse;
import static vsdk.toolkit.io.geometry.ParametricCurvePersistenceTest.throughIndentedText;

/**
Writes bicubic patches as XML elements and reads them back.
*/
class ParametricBiCubicPatchPersistenceTest
{
    /// The contour of the Ferguson patch created by the scene editor
    private static ParametricCurve editorContour()
    {
        ParametricCurve contour = new ParametricCurve();
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0), new Vector3Dd(1, 0, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(1, 1, 0.4), new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0)
        }, ParametricCurve.HERMITE);
        contour.addPoint(new Vector3Dd[] {
            new Vector3Dd(0, 1, 0), new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -1, 0)
        }, ParametricCurve.HERMITE);
        return contour;
    }

    private static ParametricBiCubicPatch fergusonPatch()
    {
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildFergusonPatch(editorContour());
        patch.setApproximationSteps(20);
        return patch;
    }

    @Test
    void given_fergusonPatch_when_writingAnIndentedFileAndReadingItBack_then_evaluatesTheSame()
        throws Exception
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = fergusonPatch();
        Document document = newDocument();
        Element element = throughIndentedText(
            ParametricBiCubicPatchPersistence.toElement(patch, document),
            document);

        // Action
        ParametricBiCubicPatch read =
            ParametricBiCubicPatchPersistence.nodeToParametricBiCubicPatch(
                element);

        // Assert
        assertThat(read.getType()).isEqualTo(ParametricBiCubicPatch.FERGUSON);
        assertThat(read.getApproximationSteps()).isEqualTo(20);
        assertThat(read.getContourCurve().getPointSize()).isEqualTo(4);
        for ( int i = 0; i <= 4; i++ ) {
            for ( int j = 0; j <= 4; j++ ) {
                assertThat(read.evaluate(i / 4.0, j / 4.0))
                    .isEqualTo(patch.evaluate(i / 4.0, j / 4.0));
            }
        }
    }

    @Test
    void given_patch_when_writing_then_hasItsAttributesAndContour()
        throws Exception
    {
        // 1. Arrange
        ParametricBiCubicPatch patch = fergusonPatch();

        // Action
        Element element = ParametricBiCubicPatchPersistence.toElement(
            patch, newDocument());

        // Assert
        assertThat(element.getNodeName()).isEqualTo("ParametricBiCubicPatch");
        assertThat(element.getAttribute("type")).isEqualTo("7");
        assertThat(element.getAttribute("approximationSteps")).isEqualTo("20");
        assertThat(element.getChildNodes().getLength()).isEqualTo(1);
        assertThat(element.getFirstChild().getNodeName())
            .isEqualTo("ParametricCurve");
    }

    @Test
    void given_patchOfAnotherType_when_reading_then_setsItsContourAndType()
        throws Exception
    {
        // 1. Arrange
        Element element = parse(
            "<ParametricBiCubicPatch type=\"4\">\n" +
            "  <ParametricCurve>\n" +
            "    <Point type=\"2\"><Vector3Dd>1 2 3</Vector3Dd></Point>\n" +
            "  </ParametricCurve>\n" +
            "</ParametricBiCubicPatch>\n");

        // Action
        ParametricBiCubicPatch read =
            ParametricBiCubicPatchPersistence.nodeToParametricBiCubicPatch(
                element);

        // Assert
        assertThat(read.getType()).isEqualTo(ParametricCurve.HERMITE);
        assertThat(read.getApproximationSteps())
            .isEqualTo(new ParametricBiCubicPatch().getApproximationSteps());
        assertThat(read.getContourCurve().getPoint(0))
            .containsExactly(new Vector3Dd(1, 2, 3));
    }

    @Test
    void given_bezierPatch_when_writing_then_throwsXmlException()
    {
        // 1. Arrange
        Vector3Dd[][] points = new Vector3Dd[4][4];
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                points[i][j] = new Vector3Dd(i, j, 0);
            }
        }
        ParametricBiCubicPatch patch = new ParametricBiCubicPatch();
        patch.buildBezierPatch(points);

        // Action + Assert
        assertThatThrownBy(() -> ParametricBiCubicPatchPersistence.toElement(
            patch, newDocument())).isInstanceOf(XmlException.class);
    }

    @ParameterizedTest
    @ValueSource(strings = {
        "<ParametricCurve/>",
        "<ParametricBiCubicPatch><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\" approximationSteps=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"> </ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve>" +
            "<Point type=\"4\"><Vector3Dd>0 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd></Point>" +
            "<Point type=\"4\"><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd></Point>" +
            "<Point type=\"4\"><Vector3Dd>1 1 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>-1 0 0</Vector3Dd></Point>" +
            "<Point type=\"4\"><Vector3Dd>0 1 0</Vector3Dd></Point>" +
            "</ParametricCurve></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"4\"><ParametricCurve><Point/></ParametricCurve></ParametricBiCubicPatch>"})
    void given_malformedPatch_when_reading_then_throwsXmlException(String text)
        throws Exception
    {
        // 1. Arrange
        Element element = parse(text);

        // Action + Assert
        assertThatThrownBy(() -> ParametricBiCubicPatchPersistence
            .nodeToParametricBiCubicPatch(element))
            .isInstanceOf(XmlException.class);
    }
}
