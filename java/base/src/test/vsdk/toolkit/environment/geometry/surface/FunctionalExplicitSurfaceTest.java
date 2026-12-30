package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class FunctionalExplicitSurfaceTest
{
    private static final double EPSILON = 1e-9;

    @Test
    void given_aFunction_when_tessellated_then_theVertexesAreOnTheSurface()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x*y/2");

        // Action
        surface.setBounds(-1, 0, -10, 3, 2, 10);
        surface.setTesselationHint(8, 4);
        TriangleMesh mesh = surface.getInternalTriangleMesh();

        // Assert
        double[] p = mesh.getVertexPositions();
        assertThat(mesh.getNumVertices()).isEqualTo(9*5);
        assertThat(mesh.getNumTriangles()).isEqualTo(2*8*4);
        for ( int i = 0; i < mesh.getNumVertices(); i++ ) {
            assertThat(p[3*i]).isCloseTo(-1 + 0.5*(i % 9), within(EPSILON));
            assertThat(p[3*i+1]).isCloseTo(0.5*(i / 9), within(EPSILON));
            assertThat(p[3*i+2]).isCloseTo(p[3*i]*p[3*i+1]/2, within(EPSILON));
            assertThat(mesh.getVertexNormals()[3*i+2]).isPositive();
        }
        assertThat(surface.getMinMax()).containsExactly(new double[] {-1, 0, -1, 3, 2, 3}, within(EPSILON));
        assertThat(surface.getFunctionExpression()).isEqualTo("x*y/2");
        assertThat(surface.getTesselationHintX()).isEqualTo(8);
        assertThat(surface.getTesselationHintY()).isEqualTo(4);
        assertThat(new double[] { surface.getMinXBound(), surface.getMinYBound(), surface.getMinZBound(),
            surface.getMaxXBound(), surface.getMaxYBound(), surface.getMaxZBound() })
            .containsExactly(-1, 0, -10, 3, 2, 10);
    }

    @Test
    void given_aFunctionOutOfTheBounds_when_tessellated_then_itIsCutAtThem()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("4*x");

        // Action
        double[] minMax = surface.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(new double[] {-1, -1, -1, 1, 1, 1}, within(EPSILON));
    }

    @Test
    void given_aSurface_when_aRayHitsIt_then_itGivesThePointAndNormal()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x/2");
        Ray ray = new Ray(new Vector3Dd(0.3, 0.1, 5), new Vector3Dd(0, 0, -1));
        Ray away = new Ray(new Vector3Dd(0.3, 0.1, 5), new Vector3Dd(0, 0, 1));
        RayHit hit = new RayHit();
        RayHit extra = new RayHit();
        Vector3Dd normal = new Vector3Dd(-0.5, 0, 1).normalized();

        // Action
        boolean found = surface.doIntersectionFirstHit(ray, hit);
        Ray hitRay = surface.doIntersectionFirstHit(ray);
        surface.doExtraInformation(ray, hitRay.getT(), extra);

        // Assert
        assertThat(found).isTrue();
        assertThat(hitRay.getT()).isCloseTo(4.85, within(EPSILON));
        for ( RayHit h : new RayHit[] { hit, extra } ) {
            assertThat(h.getPoint().subtract(new Vector3Dd(0.3, 0.1, 0.15)).length()).isLessThan(EPSILON);
            assertThat(h.getNormal().subtract(normal).length()).isLessThan(EPSILON);
        }
        assertThat(surface.doIntersectionFirstHit(away)).isNull();
        assertThat(surface.doContainmentTest(new Vector3Dd(0, 0, 0.05), 0.1))
            .isEqualTo(FunctionalExplicitSurface.LIMIT);
        assertThat(surface.doContainmentTest(new Vector3Dd(0, 0, 0.5), 0.1))
            .isEqualTo(FunctionalExplicitSurface.OUTSIDE);
    }

    @Test
    void given_aSurface_when_exportedToQuads_then_theyAreItsCells()
    {
        // 1. Arrange
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface("x+y");
        surface.setTesselationHint(3, 2);

        // Action
        QuadMesh mesh = surface.exportToQuadMesh();

        // Assert
        assertThat(mesh.getNumVertices()).isEqualTo(12);
        assertThat(mesh.getNumQuads()).isEqualTo(6);
        assertThat(mesh.getVertexPositions())
            .containsExactly(surface.getInternalTriangleMesh().getVertexPositions());
        assertThat(java.util.Arrays.copyOfRange(mesh.getQuadIndices(), 16, 20))
            .containsExactly(5, 6, 10, 9);
    }

    @Test
    void given_aWrongExpression_when_created_then_theSurfaceIsThePlaneZ0()
    {
        // 1. Arrange
        String expression = "x+*(y";

        // Action
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface(expression);

        // Assert
        assertThat(surface.getMinMax()).containsExactly(new double[] {-1, -1, 0, 1, 1, 0}, within(EPSILON));
    }

    @Test
    void given_anUnknownVariable_when_created_then_thereIsNoSurface()
    {
        // 1. Arrange
        String expression = "x+w";

        // Action
        FunctionalExplicitSurface surface = new FunctionalExplicitSurface(expression);

        // Assert
        assertThat(surface.exportToQuadMesh()).isNull();
        assertThat(surface.doIntersectionFirstHit(
            new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)))).isNull();
    }
}
