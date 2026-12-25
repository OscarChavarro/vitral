package vsdk.toolkit.io.geometry.stepCad.reader;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.io.geometry.stepCad.StepLengthUnit;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.box;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.frame;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.positions;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.read;
import static vsdk.toolkit.io.geometry.stepCad.StepSolidFixtures.write;

class StepReaderTest
{
    /** The text of the entity with the id. */
    private static String entity(String text, int id)
    {
        Matcher m = Pattern.compile("\n#" + id + "=([^;]*);").matcher(text);
        assertThat(m.find()).as("entity #%d", id).isTrue();
        return m.group(1);
    }

    private static List<Integer> references(String text)
    {
        List<Integer> ids = new ArrayList<>();
        Matcher m = Pattern.compile("#(\\d+)").matcher(text);
        while ( m.find() ) {
            ids.add(Integer.parseInt(m.group(1)));
        }
        return ids;
    }

    /**
    Writes the first ADVANCED_FACE with the opposite sense: same_sense .F.,
    its oriented edges in the reverse order and each of the other
    orientation. It is the same face.
    */
    private static String withFirstFaceReversed(String text)
    {
        Matcher face = Pattern.compile("\n(#\\d+)=ADVANCED_FACE\\('',\\((#\\d+)\\)(,#\\d+),\\.T\\.\\);")
            .matcher(text);
        assertThat(face.find()).isTrue();
        int boundId = Integer.parseInt(face.group(2).substring(1));
        int loopId = references(entity(text, boundId)).get(0);
        String loop = entity(text, loopId);
        List<Integer> edges = references(loop);
        String result = text.replace(face.group(0), "\n" + face.group(1) +
            "=ADVANCED_FACE('',(" + face.group(2) + ")" + face.group(3) +
            ",.F.);");
        List<String> reversed = new ArrayList<>();
        for ( int i = edges.size() - 1; i >= 0; i-- ) {
            reversed.add("#" + edges.get(i));
        }
        result = result.replace("\n#" + loopId + "=" + loop + ";", "\n#" +
            loopId + "=EDGE_LOOP('',(" + String.join(",", reversed) + "));");
        for ( int edgeId : edges ) {
            String edge = entity(result, edgeId);
            String other = edge.endsWith(".T.)") ?
                edge.replace(",.T.)", ",.F.)") : edge.replace(",.F.)", ",.T.)");
            result = result.replace("\n#" + edgeId + "=" + edge + ";",
                "\n#" + edgeId + "=" + other + ";");
        }
        return result;
    }

    @Test
    void given_writtenSolids_when_readingBack_then_hasTheirVerticesAndFaces()
        throws Exception
    {
        for ( StepLengthUnit unit : StepLengthUnit.values() ) {
            for ( PolyhedralBoundedSolid solid :
                      new PolyhedralBoundedSolid[] {box(), frame()} ) {
                // 1. Arrange
                String text = write(solid, "solid", unit);

                // Action
                PolyhedralBoundedSolid back = read(text);

                // Assert
                assertThat(positions(back)).as(unit.name())
                    .isEqualTo(positions(solid));
                assertThat(back.getPolygonsList().size())
                    .isEqualTo(solid.getPolygonsList().size());
                assertThat(back.getEdgesList().size())
                    .isEqualTo(solid.getEdgesList().size());
                assertThat(back.getMaxVertexId())
                    .isEqualTo(back.getVerticesList().size());
                assertThat(back.getMaxFaceId())
                    .isEqualTo(back.getPolygonsList().size());
                assertThat(PolyhedralBoundedSolidValidationEngine
                    .validateIntermediate(back, false)).isTrue();
            }
        }
    }

    @Test
    void given_writtenBox_when_readingBack_then_numbersInTheOrderOfTheFile()
        throws Exception
    {
        // 1. Arrange
        String text = write(box(), "box", StepLengthUnit.METERS);

        // Action
        PolyhedralBoundedSolid back = read(text);

        // Assert
        for ( int i = 0; i < back.getVerticesList().size(); i++ ) {
            var vertex = back.getVerticesList().get(i);
            assertThat(vertex.getId()).isEqualTo(i + 1);
            assertThat(vertex.getEmanatingHalfEdge().getStartingVertex())
                .isSameAs(vertex);
        }
        assertThat(back.getEdgesList().get(0).getRightHalf().getStartingVertex().getId())
            .isEqualTo(1);
    }

    @Test
    void given_faceWithTheOppositeSense_when_reading_then_buildsTheSameSolid()
        throws Exception
    {
        // 1. Arrange
        String text = write(box(), "box", StepLengthUnit.METERS);
        String reversed = withFirstFaceReversed(text);

        // Action
        PolyhedralBoundedSolid back = read(reversed);

        // Assert
        assertThat(reversed).isNotEqualTo(text).contains(",.F.);");
        PolyhedralBoundedSolid same = read(text);
        assertThat(positions(back)).isEqualTo(positions(same));
        var loop = back.getPolygonsList().get(0).getBoundariesList().get(0);
        var sameLoop = same.getPolygonsList().get(0).getBoundariesList().get(0);
        for ( int i = 0; i < loop.getHalfEdgesList().size(); i++ ) {
            assertThat(loop.getHalfEdgesList().get(i).getStartingVertex().getPosition())
                .isEqualTo(sameLoop.getHalfEdgesList().get(i).getStartingVertex()
                    .getPosition());
        }
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(back, false)).isTrue();
    }

    @Test
    void given_siPrefixes_when_reading_then_scalesToMetres() throws Exception
    {
        // 1. Arrange
        String text = write(box(), "box", StepLengthUnit.METERS);
        String[] prefixes = {".ATTO.", ".FEMTO.", ".PICO.", ".NANO.",
            ".MICRO.", ".MILLI.", ".CENTI.", ".DECI.", ".DECA.", ".HECTO.",
            ".KILO.", ".MEGA.", ".GIGA.", ".TERA.", ".OTHER."};
        double[] scales = {1e-18, 1e-15, 1e-12, 1e-9, 1e-6, 1e-3, 1e-2, 1e-1,
            1e1, 1e2, 1e3, 1e6, 1e9, 1e12, 1};

        for ( int i = 0; i < prefixes.length; i++ ) {
            // Action
            PolyhedralBoundedSolid back = read(text.replace(
                "SI_UNIT($,.METRE.)", "SI_UNIT(" + prefixes[i] + ",.METRE.)"));

            // Assert
            double top = 0;
            for ( int v = 0; v < back.getVerticesList().size(); v++ ) {
                top = Math.max(top,
                    back.getVerticesList().get(v).getPosition().z());
            }
            assertThat(top).as(prefixes[i]).isEqualTo(3.0 * scales[i]);
        }
    }

    @Test
    void given_file_when_reading_then_readsIt() throws Exception
    {
        // 1. Arrange
        String path = tempDir() + "step_" + Thread.currentThread().getId() +
            ".step";
        try ( FileOutputStream out = new FileOutputStream(path) ) {
            out.write(write(box(), "box", StepLengthUnit.MILLIMETERS)
                .getBytes(StandardCharsets.US_ASCII));
        }

        // Action
        PolyhedralBoundedSolid back;
        try {
            back = StepReader.readSolid(new File(path));
        }
        finally {
            removeFile(path);
        }

        // Assert
        assertThat(positions(back)).isEqualTo(positions(box()));
    }

    @Test
    void given_brokenFiles_when_reading_then_throws() throws Exception
    {
        // 1. Arrange
        String text = write(box(), "box", StepLengthUnit.METERS);
        String shell = entity(text, references(
            entity(text, Integer.parseInt(text.replaceAll(
                "(?s).*\n#(\\d+)=MANIFOLD_SOLID_BREP.*", "$1")))).get(0));
        String withoutAFace = text.replace(shell,
            shell.replaceFirst("\\(#\\d+,", "("));
        int vertexPointId = Integer.parseInt(text.replaceAll(
            "(?s).*?\n#(\\d+)=VERTEX_POINT.*", "$1"));
        int pointId = references(entity(text, vertexPointId)).get(0);
        String point = "\n#" + pointId + "=" + entity(text, pointId) + ";";
        String[] cases = {
            text.replace("DATA;", "DAT;"),
            text.substring(0, text.lastIndexOf("ENDSEC;")),
            text.replace("MANIFOLD_SOLID_BREP", "BREP_WITH_VOIDS"),
            text.replace("CLOSED_SHELL", "OPEN_SHELL"),
            text.replace(point, "\n"),
            withoutAFace
        };
        String[] problems = {"'DATA;'", "'ENDSEC;'", "no MANIFOLD_SOLID_BREP",
            "is OPEN_SHELL", "was not found", "exactly two ORIENTED_EDGEs"};

        for ( int i = 0; i < cases.length; i++ ) {
            final String broken = cases[i];

            // Action / Assert
            assertThatThrownBy(() -> read(broken)).as(problems[i])
                .isInstanceOf(RuntimeException.class)
                .hasMessageContaining(problems[i]);
        }
        assertThatThrownBy(() -> StepReader.readSolid((File)null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> StepReader.readSolid((InputStream)null))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
