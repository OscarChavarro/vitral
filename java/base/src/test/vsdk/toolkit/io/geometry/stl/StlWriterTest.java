package vsdk.toolkit.io.geometry.stl;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.io.FilePersistenceElement;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class StlWriterTest
{
    private static final double EPSILON = 1.0e-5;

    @Test
    void given_boxSolid_when_exporting_then_writesBinaryStlWithTwelveFacets()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, output);

        // Assert
        byte[] bytes = output.toByteArray();
        assertThat(bytes.length).isEqualTo(84 + 12 * 50);

        ParsedStl stl = parseBinaryStl(bytes);
        assertThat(stl.triangleCount).isEqualTo(12);
        assertThat(stl.facets).hasSize(12);
        assertThat(stl.header).contains("Vitral");

        int i;
        for ( i = 0; i < stl.facets.size(); i++ ) {
            Facet facet = stl.facets.get(i);
            assertThat(facet.attributeByteCount).isZero();
            assertThat(facet.normal.length()).isCloseTo(1.0,
                org.assertj.core.data.Offset.offset(1.0e-4));

            Vector3Dd cross = facet.vertex1.subtract(facet.vertex0)
                .crossProduct(facet.vertex2.subtract(facet.vertex0));
            assertThat(cross.length()).isGreaterThan(0.0);
            assertThat(cross.normalized().dotProduct(facet.normal))
                .isGreaterThan(0.999);
        }
    }

    @Test
    void given_sameSolid_when_exportingWithScaleFactor_then_verticesScaleAndNormalsStayEqual()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        ByteArrayOutputStream unscaledOutput = new ByteArrayOutputStream();
        ByteArrayOutputStream scaledOutput = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, unscaledOutput, 1.0);
        StlWriter.exportSolid(solid, scaledOutput, 1000.0);

        // Assert
        ParsedStl unscaled = parseBinaryStl(unscaledOutput.toByteArray());
        ParsedStl scaled = parseBinaryStl(scaledOutput.toByteArray());

        assertThat(scaled.triangleCount).isEqualTo(unscaled.triangleCount);
        int i;
        for ( i = 0; i < unscaled.facets.size(); i++ ) {
            Facet a = unscaled.facets.get(i);
            Facet b = scaled.facets.get(i);
            assertVectorClose(b.normal, a.normal, EPSILON);
            assertVectorClose(b.vertex0, a.vertex0.multiply(1000.0), 1.0e-3);
            assertVectorClose(b.vertex1, a.vertex1.multiply(1000.0), 1.0e-3);
            assertVectorClose(b.vertex2, a.vertex2.multiply(1000.0), 1.0e-3);
        }
    }

    @Test
    void given_rotatedSolid_when_exporting_then_preservesOriginalVertexPositionsAndClosedEdges()
        throws Exception
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        Matrix4x4d rotation = new Matrix4x4d();
        rotation = rotation.eulerAnglesRotation(0.37, 0.41, 0.19);
        PolyhedralBoundedSolidModeler.applyTransformation(solid, rotation);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();

        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, output);

        // Assert
        ParsedStl stl = parseBinaryStl(output.toByteArray());
        ArrayList<String> expectedVertices = new ArrayList<>();
        int i;
        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            expectedVertices.add(asFloatKey(solid.getVerticesList().get(i).getPosition()));
        }

        for ( i = 0; i < stl.facets.size(); i++ ) {
            Facet facet = stl.facets.get(i);
            assertThat(expectedVertices).contains(asFloatKey(facet.vertex0));
            assertThat(expectedVertices).contains(asFloatKey(facet.vertex1));
            assertThat(expectedVertices).contains(asFloatKey(facet.vertex2));
        }
        assertThat(countBoundaryEdges(stl)).isZero();
    }

    @Test
    void given_boxWithThroughHole_when_exporting_then_triangulatesFacesWithHolesAndStaysClosed()
        throws Exception
    {
        // 1. Arrange
        // The top and bottom faces have an inner loop, the square of the hole
        PolyhedralBoundedSolid solid = PolyhedralBoundedSolidModeler.setOp(
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0,
                0.0, 0.0, 0.0),
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 3.0,
                0.0, 0.0, 0.0),
            PolyhedralBoundedSolidModeler.SUBTRACT);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, output);

        // Assert
        // 8 triangles on each face with a hole, 2 on each of the 8 walls
        ParsedStl stl = parseBinaryStl(output.toByteArray());
        assertThat(stl.triangleCount).isEqualTo(32);
        assertThat(countBoundaryEdges(stl)).isZero();
        int i;
        for ( i = 0; i < stl.facets.size(); i++ ) {
            Facet facet = stl.facets.get(i);
            Vector3Dd cross = facet.vertex1.subtract(facet.vertex0)
                .crossProduct(facet.vertex2.subtract(facet.vertex0));
            assertThat(cross.normalized().dotProduct(facet.normal))
                .isGreaterThan(0.999);
            Vector3Dd center = facet.vertex0.add(facet.vertex1)
                .add(facet.vertex2).multiply(1.0 / 3.0);
            boolean insideHole = Math.abs(center.x()) < 0.5 - EPSILON &&
                Math.abs(center.y()) < 0.5 - EPSILON;
            assertThat(insideHole).as("facet %d covers the hole", i).isFalse();
        }
    }

    @Test
    void given_invalidScaleFactor_when_exporting_then_rejectsArgument()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, output, 0.0))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("scaleFactor");
    }

    @Test
    void given_nullSolidOrStream_when_exporting_then_rejectsArgument()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(null, output))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("solid");
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, null))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("outputStream");
    }

    @Test
    void given_scaleFactorBeyondTheFloatRange_when_exporting_then_rejectsWithoutWriting()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, output, 1.0e300))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("32-bit float");
        assertThat(output.size()).isZero();
    }

    @Test
    void given_solidWithCollapsedEdge_when_exporting_then_reportsDegenerateEdge()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);
        _PolyhedralBoundedSolidVertex start = edge.getRightHalf().getStartingVertex();
        _PolyhedralBoundedSolidVertex end = edge.getLeftHalf().getStartingVertex();
        end.setPosition(start.getPosition());
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, output))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("edge")
            .hasMessageContaining("degenerate");
    }

    @Test
    void given_solidWithNonPlanarFace_when_exporting_then_reportsFaceCoplanarityFailure()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge halfEdge =
            face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidVertex vertex = halfEdge.getStartingVertex();
        vertex.setPosition(vertex.getPosition().withZ(vertex.getPosition().z() + 0.25));
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, output))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("not coplanar");
    }

    @Test
    void given_faceWithTwoLoopsOnTheSameBoundary_when_exporting_then_reportsInvalidLoops()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop copy = new _PolyhedralBoundedSolidLoop(face);
        copy.setBoundaryStartHalfEdge(face.getBoundariesList().get(0).getBoundaryStartHalfEdge());
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(solid, output))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("invalid face loop geometry");
        assertThat(output.size()).isZero();
    }

    @Test
    void given_solidThatIsNotClosed_when_exporting_then_reportsNonManifoldSolid()
    {
        // 1. Arrange
        // A face is removed, and an edge loses one of its half edges
        PolyhedralBoundedSolid withoutFace =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        withoutFace.getPolygonsList().remove(withoutFace.getPolygonsList().size() - 1);
        PolyhedralBoundedSolid withoutHalfEdge =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        withoutHalfEdge.getEdgesList().get(0).setLeftHalf(null);
        ByteArrayOutputStream output = new ByteArrayOutputStream();

        // Action / Assert
        assertThatThrownBy(() -> StlWriter.exportSolid(withoutFace, output))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("validateIntermediate");
        assertThatThrownBy(() -> StlWriter.exportSolid(withoutHalfEdge, output))
            .isInstanceOf(IllegalStateException.class)
            .hasMessageContaining("validateIntermediate");
        assertThat(output.size()).isZero();
    }

    private static ParsedStl parseBinaryStl(byte[] bytes)
        throws Exception
    {
        ByteArrayInputStream input = new ByteArrayInputStream(bytes);
        byte[] headerBytes = new byte[80];
        FilePersistenceElement.readBytes(input, headerBytes);
        long triangleCount = FilePersistenceElement.readLongLE(input);
        ArrayList<Facet> facets = new ArrayList<>();

        long i;
        for ( i = 0; i < triangleCount; i++ ) {
            Vector3Dd normal = readVector(input);
            Vector3Dd a = readVector(input);
            Vector3Dd b = readVector(input);
            Vector3Dd c = readVector(input);
            int attributeByteCount = FilePersistenceElement.readSignedShortLE(input);
            facets.add(new Facet(normal, a, b, c, attributeByteCount));
        }

        return new ParsedStl(new String(headerBytes).trim(), triangleCount, facets);
    }

    private static Vector3Dd readVector(ByteArrayInputStream input)
        throws Exception
    {
        return new Vector3Dd(
            FilePersistenceElement.readFloatLE(input),
            FilePersistenceElement.readFloatLE(input),
            FilePersistenceElement.readFloatLE(input));
    }

    private static void assertVectorClose(Vector3Dd actual, Vector3Dd expected,
                                          double epsilon)
    {
        assertThat(actual.epsilonEquals(expected, epsilon)).isTrue();
    }

    private static int countBoundaryEdges(ParsedStl stl)
    {
        java.util.HashMap<String, Integer> edgeCounts = new java.util.HashMap<>();
        int i;
        for ( i = 0; i < stl.facets.size(); i++ ) {
            Facet facet = stl.facets.get(i);
            increment(edgeCounts, edgeKey(facet.vertex0, facet.vertex1));
            increment(edgeCounts, edgeKey(facet.vertex1, facet.vertex2));
            increment(edgeCounts, edgeKey(facet.vertex2, facet.vertex0));
        }

        int boundaryEdges = 0;
        for ( int count : edgeCounts.values() ) {
            if ( count == 1 ) {
                boundaryEdges++;
            }
        }
        return boundaryEdges;
    }

    private static void increment(java.util.HashMap<String, Integer> counts,
                                  String key)
    {
        counts.put(key, counts.getOrDefault(key, 0) + 1);
    }

    private static String edgeKey(Vector3Dd a, Vector3Dd b)
    {
        String aKey = asFloatKey(a);
        String bKey = asFloatKey(b);
        if ( aKey.compareTo(bKey) <= 0 ) {
            return aKey + "|" + bKey;
        }
        return bKey + "|" + aKey;
    }

    private static String asFloatKey(Vector3Dd vector)
    {
        return Float.floatToIntBits((float)vector.x()) + ","
            + Float.floatToIntBits((float)vector.y()) + ","
            + Float.floatToIntBits((float)vector.z());
    }

    private static final class ParsedStl {
        final String header;
        final long triangleCount;
        final List<Facet> facets;

        ParsedStl(String header, long triangleCount, List<Facet> facets)
        {
            this.header = header;
            this.triangleCount = triangleCount;
            this.facets = facets;
        }
    }

    private static final class Facet {
        final Vector3Dd normal;
        final Vector3Dd vertex0;
        final Vector3Dd vertex1;
        final Vector3Dd vertex2;
        final int attributeByteCount;

        Facet(Vector3Dd normal, Vector3Dd a, Vector3Dd b,
              Vector3Dd c, int attributeByteCount)
        {
            this.normal = normal;
            this.vertex0 = a;
            this.vertex1 = b;
            this.vertex2 = c;
            this.attributeByteCount = attributeByteCount;
        }
    }
}
