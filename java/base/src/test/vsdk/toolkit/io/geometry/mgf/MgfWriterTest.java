package vsdk.toolkit.io.geometry.mgf;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/** What MgfWriter writes is what MgfReader gives back */
class MgfWriterTest
{
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static final ColorRgb GRAY = new ColorRgb(0.5, 0.5, 0.5);
    private static final List<Vector3Dd> SQUARE = List.of(new Vector3Dd(0.0, 0.0, 0.0),
        new Vector3Dd(2.0, 0.0, 0.0), new Vector3Dd(2.0, 2.0, 0.0), new Vector3Dd(0.0, 2.0, 0.0));

    private ByteArrayOutputStream file;
    private MgfWriter writer;

    @BeforeEach
    void open() throws IOException
    {
        file = new ByteArrayOutputStream();
        writer = new MgfWriter(new FilePersistenceElement(file));
    }

    private String text()
    {
        return file.toString(StandardCharsets.US_ASCII);
    }

    private static void expectColor(double[] color, ColorRgb expected)
    {
        double tolerance = 2.0e-6 * Math.max(1.0, expected.getR() + expected.getG() + expected.getB());
        assertThat(color[0]).isCloseTo(expected.getR(), within(tolerance));
        assertThat(color[1]).isCloseTo(expected.getG(), within(tolerance));
        assertThat(color[2]).isCloseTo(expected.getB(), within(tolerance));
    }

    @Test
    void given_facesInObjects_when_readBack_then_theyAreTheSame() throws IOException
    {
        // 1. Arrange
        List<Vector3Dd> wall = List.of(new Vector3Dd(0.0, 2.0, 0.0), new Vector3Dd(2.0, 2.0, 0.0),
            new Vector3Dd(-0.0000001, 2.0, 3.123456));

        // 2. Action
        writer.writeComment("Two objects\nwith one material");
        writer.defineMaterial("gray", GRAY, BLACK);
        writer.defineMaterial("white", new ColorRgb(0.9, 0.9, 0.9), BLACK);
        writer.beginObject("room-1");
        writer.writeFace("gray", SQUARE);
        writer.writeFace("white", wall);
        writer.endObject();
        writer.beginObject("room-2");
        writer.writeFace("gray", wall);
        writer.endObject();
        MgfSceneRecord scene = MgfReaderTestSupport.read(text());

        // 3. Assert
        assertThat(scene.faces).hasSize(3);
        assertThat(scene.facePoints(scene.faces.get(0))).usingElementComparator(
            (first, second) -> first.subtract(second).length() < 1.0e-9 ? 0 : 1).containsExactlyElementsOf(SQUARE);
        assertThat(scene.faceNormal(scene.faces.get(0)).z()).isCloseTo(1.0, within(1.0e-9));
        assertThat(scene.totalArea()).isCloseTo(4.0 + 2.0 * 3.123456, within(1.0e-5));
        assertThat(scene.faces).noneMatch(face -> face.withBackFace);
        assertThat(scene.faces.stream().map(face -> scene.materials.get(face.material).name).toList())
            .containsExactly("gray", "white", "gray");
        assertThat(scene.keptSurfaceNames).startsWith("room-1").endsWith("room-2");
        assertThat(scene.openedObjects).isEqualTo(2);
        assertThat(scene.closedObjects).isEqualTo(2);
        // The corners that are in the same place are one vertex
        assertThat(text().lines().filter(line -> line.startsWith("v "))).hasSize(5);
    }

    @Test
    void given_colors_when_readBack_then_theyAreTheSameWithoutWarnings() throws IOException
    {
        // 1. Arrange: also the corners of the gamut, where rounding can go out of it
        List<ColorRgb> colors = List.of(GRAY, BLACK, new ColorRgb(0.9, 0.9, 0.9), new ColorRgb(0.8, 0.0, 0.0),
            new ColorRgb(0.0, 0.7, 0.0), new ColorRgb(0.0, 0.0, 0.9), new ColorRgb(0.6, 0.43, 0.26),
            new ColorRgb(0.9, 0.9, 0.0), new ColorRgb(0.0, 0.3, 0.3));

        // 2. Action
        for ( int i = 0; i < colors.size(); i++ ) {
            writer.defineMaterial("surface" + i, colors.get(i), BLACK);
            writer.writeFace("surface" + i, SQUARE);
            writer.defineMaterial("light" + i, BLACK, colors.get(i).multiply(1000.0));
            writer.writeFace("light" + i, SQUARE);
        }
        MgfSceneRecord scene = MgfReaderTestSupport.read(text());

        // 3. Assert
        assertThat(scene.materials).hasSize(2 * colors.size());
        List<String> warnings = new ArrayList<String>();
        for ( int i = 0; i < colors.size(); i++ ) {
            MgfMaterialRecord surface = scene.materials.get(2 * i);
            MgfMaterialRecord light = scene.materials.get(2 * i + 1);
            assertThat(surface.sided).isTrue();
            assertThat(surface.hasEmission).isFalse();
            assertThat(light.hasReflection).isFalse();
            expectColor(surface.reflectionDiffuse, colors.get(i));
            expectColor(light.emissionDiffuse, colors.get(i).multiply(1000.0));
            for ( MgfMaterialRecord record : List.of(surface, light) ) {
                new MgfMaterialConverter().convert(
                    new MgfMaterialDefinition(record.name, record.mgf, true), warnings::add);
            }
        }
        assertThat(warnings).isEmpty();
    }

    @Test
    void given_whatMgfCannotHave_when_written_then_isRefused() throws IOException
    {
        writer.defineMaterial("gray", GRAY, BLACK);
        int length = file.size();

        assertThatThrownBy(() -> writer.defineMaterial("gray", GRAY, BLACK))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.defineMaterial("two words", GRAY, BLACK))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.defineMaterial("mirror", new ColorRgb(1.0, 1.0, 1.0), BLACK))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.defineMaterial("lamp", GRAY, new ColorRgb(-1.0, 0.0, 0.0)))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.beginObject("")).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.writeFace("other", SQUARE)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.writeFace("gray", SQUARE.subList(0, 2)))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.writeFace("gray",
            List.of(SQUARE.get(0), SQUARE.get(1), new Vector3Dd(Double.NaN, 0.0, 0.0))))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> writer.endObject()).isInstanceOf(IllegalStateException.class);
        assertThat(file.size()).isEqualTo(length);
    }
}
