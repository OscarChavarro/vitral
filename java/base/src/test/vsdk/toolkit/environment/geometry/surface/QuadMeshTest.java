package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.Vertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class QuadMeshTest
{
    private static final double EPSILON = 1e-9;

    /** Two unit quads with the edge x = 0 in common: one on z = 0, the other on x = 0. */
    private static QuadMesh buildCorner()
    {
        QuadMesh mesh = new QuadMesh();
        double[] positions = {
            0, 0, 0,  1, 0, 0,  1, 1, 0,  0, 1, 0,  0, 0, 1,  0, 1, 1
        };
        mesh.initVertexPositionsArray(6);
        System.arraycopy(positions, 0, mesh.getVertexPositions(), 0, positions.length);
        mesh.initQuadArrays(2);
        mesh.setQuadAt(0, 0, 1, 2, 3);
        mesh.setQuadAt(1, 0, 3, 5, 4);
        return mesh;
    }

    @Test
    void given_onlyPositionsAndNormals_when_aVertexIsSet_then_itIsReadBack()
    {
        // 1. Arrange
        QuadMesh withoutNormals = buildCorner();
        QuadMesh mesh = buildCorner();
        mesh.initVertexNormalsArray();
        Vertex in = new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 5, 6);
        Vertex out = new Vertex(new Vector3Dd(), new Vector3Dd(0, 1, 0), 7, 8);
        Vertex outWithoutNormal = new Vertex(new Vector3Dd(), new Vector3Dd(0, 1, 0), 7, 8);

        // Action
        mesh.setVertexAt(2, in);
        mesh.getVertexAt(2, out);
        withoutNormals.setVertexAt(2, in);
        withoutNormals.getVertexAt(2, outWithoutNormal);

        // Assert
        assertThat(out.getPosition()).isEqualTo(in.getPosition());
        assertThat(out.getNormal()).isEqualTo(in.getNormal());
        assertThat(out.getU()).isEqualTo(7);
        assertThat(out.getV()).isEqualTo(8);
        assertThat(outWithoutNormal.getPosition()).isEqualTo(in.getPosition());
        assertThat(outWithoutNormal.getNormal()).isEqualTo(new Vector3Dd(0, 1, 0));
    }

    @Test
    void given_twoQuads_when_calculatingNormals_then_theCommonVerticesHaveTheAverage()
    {
        // 1. Arrange
        QuadMesh mesh = buildCorner();
        double half = Math.sqrt(0.5);

        // Action
        mesh.calculateNormals();
        mesh.calculateNormals();

        // Assert
        assertThat(mesh.getVertexNormals()).containsExactly(new double[] {
            half, 0, half,  0, 0, 1,  0, 0, 1,  half, 0, half,  1, 0, 0,  1, 0, 0
        }, within(EPSILON));
    }

    @Test
    void given_aQuadWithAWrongIndex_when_calculatingNormals_then_itIsSkipped()
    {
        // 1. Arrange
        QuadMesh mesh = buildCorner();
        mesh.setQuadAt(1, 0, 3, 5, 6);

        // Action
        mesh.calculateNormals();

        // Assert
        assertThat(mesh.getVertexNormals()).containsExactly(new double[] {
            0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 1,  0, 0, 0,  0, 0, 0
        }, within(EPSILON));
    }

    @Test
    void given_vertexes_when_set_then_thePositionsAndNormalsAreCopied()
    {
        // 1. Arrange
        QuadMesh mesh = new QuadMesh();

        // Action
        mesh.setVertexes(new Vertex[] {
            new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1)),
            new Vertex(new Vector3Dd(4, 5, 6), new Vector3Dd(0, 1, 0)) });
        mesh.initVertexColorsArray();

        // Assert
        assertThat(mesh.getNumVertices()).isEqualTo(2);
        assertThat(mesh.getVertexPositions()).containsExactly(1, 2, 3, 4, 5, 6);
        assertThat(mesh.getVertexNormals()).containsExactly(0, 0, 1, 0, 1, 0);
        assertThat(mesh.getVertexColors()).hasSize(6);
        assertThat(mesh.getVertexTangents()).isNull();
        assertThat(mesh.getVertexBinormals()).isNull();
        assertThat(mesh.getVertexUvs()).isNull();
    }

    @Test
    void given_aMesh_when_aRayHitsAQuad_then_bothHalvesAreHit()
    {
        // 1. Arrange
        QuadMesh mesh = buildCorner();
        Ray first = new Ray(new Vector3Dd(0.8, 0.2, 2), new Vector3Dd(0, 0, -1));
        Ray second = new Ray(new Vector3Dd(0.2, 0.8, 2), new Vector3Dd(0, 0, -1));
        Ray miss = new Ray(new Vector3Dd(1.2, 0.8, 2), new Vector3Dd(0, 0, -1));
        RayHit extra = new RayHit();

        // Action
        Ray firstHit = mesh.doIntersectionFirstHit(first);
        Ray secondHit = mesh.doIntersectionFirstHit(second);
        Ray missHit = mesh.doIntersectionFirstHit(miss);
        mesh.doExtraInformation(first, 2, extra);
        mesh.doExtraInformation(first, 2, null);

        // Assert
        assertThat(firstHit.getT()).isCloseTo(2, within(EPSILON));
        assertThat(secondHit.getT()).isCloseTo(2, within(EPSILON));
        assertThat(missHit).isNull();
        assertThat(extra.getPoint().subtract(new Vector3Dd(0.8, 0.2, 0)).length()).isLessThan(EPSILON);
        assertThat(extra.getNormal().subtract(new Vector3Dd(0, 0, 1)).length()).isLessThan(EPSILON);
    }

    @Test
    void given_aMesh_when_exportedToTriangles_then_itHasTwoForEachQuad()
    {
        // 1. Arrange
        QuadMesh mesh = buildCorner();
        mesh.setName("corner");
        QuadMesh withNormals = buildCorner();
        withNormals.calculateNormals();

        // Action
        TriangleMeshGroup group = mesh.exportToTriangleMeshGroup();
        TriangleMeshGroup groupWithNormals = withNormals.exportToTriangleMeshGroup();
        TriangleMeshGroup empty = new QuadMesh().exportToTriangleMeshGroup();

        // Assert
        assertThat(empty.getMeshes()).isEmpty();
        assertThat(group.getMeshes()).hasSize(1);
        assertThat(group.getMeshes().get(0).getName()).isEqualTo("corner_triangulated");
        assertThat(group.getMeshes().get(0).getTriangleIndexes())
            .containsExactly(0, 1, 2, 0, 2, 3, 0, 3, 5, 0, 5, 4);
        assertThat(groupWithNormals.getMeshes().get(0).getNumTriangles()).isEqualTo(4);
    }

    @Test
    void given_aMesh_when_askingItsSize_then_itIsTheBoxOfItsVertices()
    {
        // 1. Arrange
        QuadMesh mesh = buildCorner();

        // Action
        double[] minMax = mesh.getMinMax();
        int near = mesh.doContainmentTest(new Vector3Dd(0.5, 0.5, 0.05), 0.1);
        int far = mesh.doContainmentTest(new Vector3Dd(0.5, 0.5, 0.5), 0.1);

        // Assert
        assertThat(minMax).containsExactly(0, 0, 0, 1, 1, 1);
        assertThat(near).isEqualTo(QuadMesh.LIMIT);
        assertThat(far).isEqualTo(QuadMesh.OUTSIDE);
        assertThat(mesh.toString()).contains("Number of quads:2", "Number of vertexes:6");
        assertThat(mesh.getQuadIndices()).hasSize(8);
    }
}
