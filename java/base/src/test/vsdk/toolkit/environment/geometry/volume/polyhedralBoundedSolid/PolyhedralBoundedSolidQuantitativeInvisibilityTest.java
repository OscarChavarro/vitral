package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises boundary-contact handling for quantitative invisibility queries.

<p>Traceability: APPEL hidden-line quantitative invisibility, used here
against [MANT1988] Ch. 6/10 polyhedral B-Rep topology so edge and vertex
contacts are not double-counted as volume piercings.</p>
 */
class PolyhedralBoundedSolidQuantitativeInvisibilityTest
{
    @Test
    void given_rayEnteringBoxThroughEdge_when_measuringQuantitativeInvisibility_then_countsSinglePiercing()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0,
                0.0, 0.0, 0.0);

        // Action
        int qi = solid.computeQuantitativeInvisibility(
            new Vector3Dd(-3.0, -2.0, 0.0),
            new Vector3Dd(-0.5, -0.75, 0.0));

        // Assert
        assertThat(qi).isEqualTo(1);
    }

    @Test
    void given_rayEnteringBoxThroughVertex_when_measuringQuantitativeInvisibility_then_countsSinglePiercing()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0,
                0.0, 0.0, 0.0);

        // Action
        int qi = solid.computeQuantitativeInvisibility(
            new Vector3Dd(-3.0, -2.0, -2.0),
            new Vector3Dd(-0.5, -0.75, -0.75));

        // Assert
        assertThat(qi).isEqualTo(1);
    }

    @Test
    void given_raySlidingAlongBoundaryWithoutEnteringVolume_when_measuringQuantitativeInvisibility_then_itDoesNotCountTangentialContact()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0,
                0.0, 0.0, 0.0);

        // Action
        int qi = solid.computeQuantitativeInvisibility(
            new Vector3Dd(-3.0, -2.0, -1.0),
            new Vector3Dd(3.0, 1.0, -1.0));

        // Assert
        assertThat(qi).isEqualTo(0);
    }

    @Test
    void given_pointBehindAThinPlate_when_measuringQuantitativeInvisibility_then_countsThePlate()
    {
        // 1. Arrange
        // The line of sight enters the plate 0.002 before the point on its
        // far face, closer than a thousandth of the distance to the eye
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 0.002,
                0.0, 0.0, 0.0);

        // Action
        int qi = solid.computeQuantitativeInvisibility(
            new Vector3Dd(0.2, 0.1, 3.0),
            new Vector3Dd(0.0, 0.0, -0.001));

        // Assert
        assertThat(qi).isEqualTo(1);
    }

    @Test
    void given_lineOfSightReachingThePointAlmostAlongItsFace_when_measuringQuantitativeInvisibility_then_countsTheEntry()
    {
        // 1. Arrange
        // A slab 10 long: the line of sight enters its side 1.5e-4 above the
        // bottom and reaches the point on the bottom 1 further, so it runs
        // inside, closer to the bottom than the tolerance of the slab, but
        // not along it
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(10.0, 1.0, 0.01,
                0.0, 0.0, 0.0);
        double bottom = -0.005;

        // Action
        int qi = solid.computeQuantitativeInvisibility(
            new Vector3Dd(-6.0, 0.0, bottom + 3.0e-4),
            new Vector3Dd(-4.0, 0.0, bottom));

        // Assert
        assertThat(qi).isEqualTo(1);
    }
}
