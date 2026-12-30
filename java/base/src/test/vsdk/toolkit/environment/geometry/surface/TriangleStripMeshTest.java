package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.Vertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class TriangleStripMeshTest
{
    /** Vertexes (0, 0), (0, 1), (1, 0), (1, 1), (2, 0)... of a strip on the plane z = -1. */
    private static Vertex[] buildVertexes(int n)
    {
        Vertex[] vertexes = new Vertex[n];
        for ( int i = 0; i < n; i++ ) {
            vertexes[i] = new Vertex(new Vector3Dd(i / 2, i % 2, -1));
        }
        return vertexes;
    }

    @Test
    void given_aStrip_when_exported_then_allTheTrianglesHaveTheOrientationOfTheFirst()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(buildVertexes(6));
        mesh.setStrips(new int[][] { {0, 2, 1, 3}, null, {2, 4}, {2, 4, 3, 5} });

        // Action
        TriangleMesh exported = mesh.exportToTriangleMesh();
        exported.calculateNormals();

        // Assert
        assertThat(exported.getTriangleIndexes())
            .containsExactly(0, 2, 1, 1, 2, 3, 2, 4, 3, 3, 4, 5);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(exported.getTriangleNormals()[3*i+2]).isEqualTo(1.0);
        }
    }

    @Test
    void given_aStripWithRepeatedVertexes_when_exported_then_theJoinsAreSkipped()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(buildVertexes(6));
        mesh.setStrips(new int[][] { {0, 2, 1, 1, 3, 3, 2, 4} });

        // Action
        TriangleMesh exported = mesh.exportToTriangleMesh();

        // Assert
        assertThat(exported.getTriangleIndexes()).containsExactly(0, 2, 1, 2, 3, 4);
    }

    @Test
    void given_noVertexesOrStrips_when_exported_then_thereIsNoMesh()
    {
        // 1. Arrange
        TriangleStripMesh empty = new TriangleStripMesh();
        TriangleStripMesh withoutStrips = new TriangleStripMesh();
        withoutStrips.setVertexes(buildVertexes(3));

        // Action
        TriangleMesh exportedEmpty = empty.exportToTriangleMesh();
        TriangleMesh exportedWithoutStrips = withoutStrips.exportToTriangleMesh();

        // Assert
        assertThat(exportedEmpty).isNull();
        assertThat(exportedWithoutStrips).isNull();
    }

    @Test
    void given_vertexes_when_askingTheBox_then_itContainsThem()
    {
        // 1. Arrange
        TriangleStripMesh mesh = new TriangleStripMesh();
        Vertex[] vertexes = buildVertexes(6);
        mesh.setVertexes(vertexes);
        mesh.setStrips(new int[][] { {0, 1, 2} });

        // Action
        double[] minMax = mesh.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(0, 0, -1, 2, 1, -1);
        assertThat(mesh.getVertexes()).isSameAs(vertexes);
        assertThat(mesh.getVertexAt(3)).isSameAs(vertexes[3]);
        assertThat(mesh.getStrips()).hasDimensions(1, 3);
    }

    /** A strip looking up at z = -1 and another one looking down at z = 1. */
    private static TriangleStripMesh buildTwoStrips()
    {
        Vertex[] low = buildVertexes(4);
        Vertex[] vertexes = new Vertex[8];
        for ( int i = 0; i < 4; i++ ) {
            vertexes[i] = low[i];
            vertexes[i+4] = new Vertex(low[i].getPosition().add(new Vector3Dd(0, 0, 2)));
        }
        TriangleStripMesh mesh = new TriangleStripMesh();
        mesh.setVertexes(vertexes);
        mesh.setStrips(new int[][] { {0, 2, 1, 3}, null, {0, 1}, {0, 1, 8}, {4, 5, 6, 7} });
        return mesh;
    }

    @Test
    void given_twoStrips_when_aRayIsTraced_then_theNearestOneIsHit()
    {
        // 1. Arrange
        TriangleStripMesh mesh = buildTwoStrips();
        Vector3Dd down = new Vector3Dd(0, 0, -1);

        for ( double x : new double[] {0.25, 0.75} ) { // One in each triangle
            Ray ray = new Ray(new Vector3Dd(x, x, 5), down);
            RayHit hit = new RayHit();
            RayHit onlyDistance = new RayHit(RayHit.DETAIL_NONE, false);

            // Action
            boolean found = mesh.doIntersectionFirstHit(ray, hit);
            boolean foundDistance = mesh.doIntersectionFirstHit(ray, onlyDistance);
            Ray hitRay = mesh.doIntersectionFirstHit(ray);

            // Assert
            assertThat(found && foundDistance).isTrue();
            assertThat(mesh.doIntersectionFirstHit(ray, null)).isTrue();
            assertThat(hit.getRay().getT()).isCloseTo(4, within(1e-12));
            assertThat(onlyDistance.getHitDistance()).isCloseTo(4, within(1e-12));
            assertThat(hitRay.getT()).isCloseTo(4, within(1e-12));
            assertThat(hit.getPoint().subtract(new Vector3Dd(x, x, 1)).length()).isLessThan(1e-12);
            assertThat(hit.getNormal().z()).isCloseTo(-1, within(1e-12));
        }

        Ray[] misses = {
            new Ray(new Vector3Dd(1.5, 0.25, 5), down), new Ray(new Vector3Dd(0.25, -0.25, 5), down),
            new Ray(new Vector3Dd(0.25, 0.25, -5), down),
            new Ray(new Vector3Dd(0.25, 0.25, 5), new Vector3Dd(1, 0, 0)) };
        for ( Ray miss : misses ) {
            assertThat(mesh.doIntersectionFirstHit(miss, new RayHit())).isFalse();
            assertThat(mesh.doIntersectionFirstHit(miss)).isNull();
        }
        assertThat(new TriangleStripMesh().doIntersectionFirstHit(misses[0], new RayHit())).isFalse();
    }

    @Test
    void given_twoStrips_when_theExtraInformationIsAsked_then_itIsThatOfTheTriangleAtTheDistance()
    {
        // 1. Arrange
        TriangleStripMesh mesh = buildTwoStrips();

        for ( double x : new double[] {0.25, 0.75} ) {
            Ray ray = new Ray(new Vector3Dd(x, x, 5), new Vector3Dd(0, 0, -1));
            RayHit near = new RayHit();
            RayHit far = new RayHit();

            // Action
            mesh.doExtraInformation(ray, 4 + 1e-9, near);
            mesh.doExtraInformation(ray, 6 + 1e-9, far);

            // Assert
            assertThat(near.getPoint().z()).isCloseTo(1, within(1e-8));
            assertThat(near.getNormal().z()).isCloseTo(-1, within(1e-12));
            assertThat(far.getPoint().z()).isCloseTo(-1, within(1e-8));
            assertThat(far.getNormal().z()).isCloseTo(1, within(1e-12));
        }
    }
}
