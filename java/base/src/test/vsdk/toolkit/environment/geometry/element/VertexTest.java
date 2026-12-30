package vsdk.toolkit.environment.geometry.element;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class VertexTest
{
    private static final Vector3Dd P = new Vector3Dd(1, 2, 3);
    private static final Vector3Dd X = new Vector3Dd(1, 0, 0);
    private static final Vector3Dd Y = new Vector3Dd(0, 1, 0);
    private static final Vector3Dd Z = new Vector3Dd(0, 0, 1);

    @Test
    void given_onlyAPosition_when_built_then_theFrameIsTheCanonicOne()
    {
        // Action
        List<Vertex> vertexes = List.of(new Vertex(1, 2, 3), new Vertex(P));

        // Assert
        assertThat(vertexes).allSatisfy(v -> {
            assertThat(v.getPosition()).isEqualTo(P);
            assertThat(v.getNormal()).isEqualTo(X);
            assertThat(v.getBinormal()).isEqualTo(Y);
            assertThat(v.getTangent()).isEqualTo(Z);
            assertThat(v.getU()).isZero();
            assertThat(v.getV()).isZero();
            assertThat(v.getIncidentTriangles()).isNull();
        });
    }

    @Test
    void given_aNormal_when_builtOrSet_then_itIsNormalized()
    {
        // 1. Arrange
        Vertex set = new Vertex(P);

        // Action
        Vertex built = new Vertex(P, new Vector3Dd(0, 0, 5));
        Vertex withTexture = new Vertex(P, new Vector3Dd(0, 0, 5), 0.25, 0.75);
        set.setNormal(new Vector3Dd(0, 0, 5));

        // Assert
        assertThat(List.of(built, withTexture, set)).allSatisfy(v ->
            assertThat(v.getNormal().subtract(Z).length()).isCloseTo(0, within(1e-12)));
        assertThat(withTexture.getU()).isEqualTo(0.25);
        assertThat(withTexture.getV()).isEqualTo(0.75);
    }

    @Test
    void given_allTheAttributes_when_copied_then_theyAreTheSame()
    {
        // 1. Arrange
        Vertex vertex = new Vertex(P, Z, X, Y);
        Triangle triangle = new Triangle(0, 1, 2);
        ArrayList<Triangle> triangles = new ArrayList<Triangle>(List.of(triangle));
        vertex.setU(0.5);
        vertex.setV(0.25);
        vertex.setIncidentTriangles(triangles);

        // Action
        Vertex copy = new Vertex(vertex);
        vertex.setPosition(X);
        vertex.setBinormal(Z);
        vertex.setTangent(Z);

        // Assert
        assertThat(copy.getPosition()).isEqualTo(P);
        assertThat(copy.getNormal()).isEqualTo(Z);
        assertThat(copy.getBinormal()).isEqualTo(X);
        assertThat(copy.getTangent()).isEqualTo(Y);
        assertThat(copy.getIncidentTriangleAt(0)).isSameAs(triangle);
        assertThat(copy).hasToString("v " + P + " n " + Z + " UV<0.50, 0.25>");
        assertThat(vertex.getPosition()).isEqualTo(X);
        assertThat(vertex.getBinormal()).isEqualTo(Z);
        assertThat(vertex.getTangent()).isEqualTo(Z);
    }
}
