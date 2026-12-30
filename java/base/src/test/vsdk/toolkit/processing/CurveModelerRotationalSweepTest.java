package vsdk.toolkit.processing;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises rotational sweep generation from an open wire profile represented
as a polyhedral bounded solid.

<p>Traceability: [MANT1988] Ch. 12.3/12.5 sweep construction and the
Euler-operator profile construction style from Ch. 11.5.</p>
 */
class CurveModelerRotationalSweepTest
{
    @Test
    void given_wireWithOneEndpointOnXAxis_when_rotationalSweep_then_returnsValidSolid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid wire = createWireProfile(
            new Vector3Dd(0.0, 0.0, 0.0),
            new Vector3Dd(0.8, 0.35, 0.0),
            new Vector3Dd(1.2, 0.5, 0.0));

        // Action
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(wire, 16);

        // Assert
        assertThat(wire.getPolygonsList().size()).isGreaterThan(0);
        assertThat(wire.getEdgesList().size()).isGreaterThan(0);
        assertThat(wire.getVerticesList().size()).isGreaterThan(3);
    }

    @Test
    void given_wireWithBothEndpointsOnXAxis_when_rotationalSweep_then_returnsValidSolid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid wire = createWireProfile(
            new Vector3Dd(0.0, 0.0, 0.0),
            new Vector3Dd(0.6, 0.4, 0.0),
            new Vector3Dd(1.1, 0.0, 0.0));

        // Action
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(wire, 18);

        // Assert
        assertThat(wire.getPolygonsList().size()).isGreaterThan(0);
        assertThat(wire.getEdgesList().size()).isGreaterThan(0);
        assertThat(wire.getVerticesList().size()).isGreaterThan(3);
    }

    private static PolyhedralBoundedSolid createWireProfile(Vector3Dd p0,
                                                            Vector3Dd p1,
                                                            Vector3Dd p2)
    {
        PolyhedralBoundedSolid wire = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(wire, p0, 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(wire, 1, 1, 2, p1);
        PolyhedralBoundedSolidEulerOperators.smev(wire, 1, 2, 3, p2);
        return wire;
    }

}
