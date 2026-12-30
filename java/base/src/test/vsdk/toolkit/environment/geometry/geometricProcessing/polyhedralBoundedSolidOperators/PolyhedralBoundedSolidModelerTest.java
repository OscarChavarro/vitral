package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.OrientedBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;
import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.solidVolume;
import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle.translation;

/**
Sweeps, solids made from curves and the entry points of the operations.

<p>Traceability: [MANT1988] Ch. 12 (sweeps), Ch. 14 (splitting), Ch. 15 (set
operations).</p>
 */
class PolyhedralBoundedSolidModelerTest
{
    private static void addCorner(ParametricCurve curve, double x, double y)
    {
        curve.addPoint(new Vector3Dd[] { new Vector3Dd(x, y, 0) }, ParametricCurve.CORNER);
    }

    private static void addContour(ParametricCurve curve, double[][] points)
    {
        for ( double[] point : points ) {
            addCorner(curve, point[0], point[1]);
        }
        addCorner(curve, points[0][0], points[0][1]);
    }

    private static PolyhedralBoundedSolid box(double x)
    {
        return new OrientedBox(1, 1, 1, translation(x, 0, 0)).toSolid();
    }

    @Test
    void given_aContourWithAHole_when_extruded_then_theSolidHasTheVolumeOfTheFrame()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        addContour(curve, new double[][] {{0, 0}, {4, 0}, {4, 4}, {0, 4}});
        curve.addPoint(null, ParametricCurve.BREAK);
        addContour(curve, new double[][] {{1, 1}, {1, 3}, {3, 3}, {3, 1}});

        // Action
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidModeler.createBrepFromParametricCurve(curve);
        int loops = solid.getPolygonsList().get(0).getBoundariesList().size();
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid, solid.getPolygonsList().get(0), translation(0, 0, 2));

        // Assert
        assertThat(loops).isEqualTo(2);
        assertThat(solid.getVerticesList().size()).isEqualTo(16);
        assertThat(solid.getPolygonsList().size()).isEqualTo(10);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(Math.abs(solidVolume(solid))).isCloseTo((16 - 4) * 2, within(1e-9));
    }

    @ParameterizedTest(name = "radii {0}, {1}, {2}")
    @CsvSource({"1, 2, 1, 36", "0, 2, 1, 25", "1, 2, 0, 25", "0, 2, 0, 14"})
    void given_aWire_when_sweptAroundTheAxis_then_isTheSolidOfItsFrustums(
        double start, double middle, double end, int vertices)
    {
        // 1. Arrange
        int sides = 12;
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(0, start, 0), 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2, new Vector3Dd(1, middle, 0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3, new Vector3Dd(4, end, 0));
        double unitArea = sides / 2.0 * Math.sin(2 * Math.PI / sides);
        double expected = unitArea / 3 * (
            (start * start + start * middle + middle * middle) +
            3 * (middle * middle + middle * end + end * end));

        // Action
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(solid, sides);

        // Assert
        assertThat(solid.getVerticesList().size()).isEqualTo(vertices);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
        assertThat(Math.abs(solidVolume(solid))).isCloseTo(expected, within(1e-9));
    }

    @Test
    void given_anInvalidSweep_when_asked_then_theWireDoesNotChange()
    {
        // 1. Arrange
        PolyhedralBoundedSolid wire = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(wire, new Vector3Dd(0, 1, 0), 1, 1);
        PolyhedralBoundedSolidEulerOperators.smev(wire, 1, 1, 2, new Vector3Dd(1, 1, 0));

        // Action
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(wire, 2);
        PolyhedralBoundedSolidModeler.rotationalSweepExtrudeWireAroundXAxis(null, 8);

        // Assert
        assertThat(wire.getVerticesList().size()).isEqualTo(2);
        assertThat(wire.getPolygonsList().size()).isEqualTo(1);
    }

    @Test
    void given_aBox_when_split_then_thePartsHaveTheVolumeOfEachSide()
    {
        // 1. Arrange
        List<PolyhedralBoundedSolid> above = new ArrayList<>();
        List<PolyhedralBoundedSolid> below = new ArrayList<>();
        PolyhedralBoundedSolid solid = new OrientedBox(1, 1, 1, translation(0, 0, 0)).toSolid();
        double lowest = Double.POSITIVE_INFINITY;
        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            lowest = Math.min(lowest, solid.getVerticesList().get(i).getPosition().z());
        }
        InfinitePlane plane = new InfinitePlane(new Vector3Dd(0, 0, 1),
            new Vector3Dd(0, 0, lowest + 0.25));

        // Action
        PolyhedralBoundedSolidModeler.split(solid, plane, above, below);

        // Assert
        assertThat(above).hasSize(1);
        assertThat(below).hasSize(1);
        assertThat(solidVolume(above.get(0))).isCloseTo(0.75, within(1e-9));
        assertThat(solidVolume(below.get(0))).isCloseTo(0.25, within(1e-9));
    }

    @ParameterizedTest(name = "operation {0}")
    @CsvSource({"1, 1.5", "2, 0.5", "3, 0.5"})
    void given_twoBoxes_when_operatedInPlace_then_theResultIsTheOneOfTheCopies(
        int operation, double expected)
    {
        // Action
        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOpDestructive(
            box(0), box(0.5), operation, false, true, true);
        PolyhedralBoundedSolid ofCopies =
            PolyhedralBoundedSolidModeler.setOp(box(0), box(0.5), operation);

        // Assert
        assertThat(solidVolume(result)).isCloseTo(expected, within(1e-9));
        assertThat(result.toString()).isEqualTo(ofCopies.toString());
    }

    @Test
    void given_aContourOfTwoPoints_when_converted_then_theSolidHasOnlyThem()
    {
        // 1. Arrange
        ParametricCurve curve = new ParametricCurve();
        addContour(curve, new double[][] {{0, 0}, {4, 0}});

        // Action
        PolyhedralBoundedSolid solid = PolyhedralBoundedSolidModeler.createBrepFromParametricCurve(curve);

        // Assert
        assertThat(solid.getVerticesList().size()).isEqualTo(2);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isFalse();
    }
}
