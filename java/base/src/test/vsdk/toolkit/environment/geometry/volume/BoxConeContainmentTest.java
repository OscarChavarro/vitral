package vsdk.toolkit.environment.geometry.volume;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the classification of points against boxes (centered at the
origin) and cones (axis along Z, base at z = 0), as used by the voxelization
of solids.
 */
class BoxConeContainmentTest
{
    private static final double TOLERANCE = 0.01;

    @Test
    void given_box_when_pointsClassified_then_insideLimitAndOutsideAreDistinguished()
    {
        // 1. Arrange
        Box box = new Box(2, 4, 6);

        // Action
        int firstContainment = box.doContainmentTest(new Vector3Dd(0.5, -1.5, 2.5), TOLERANCE);
        int secondContainment = box.doContainmentTest(new Vector3Dd(1.0, 0, 0), TOLERANCE);
        int thirdContainment = box.doContainmentTest(new Vector3Dd(0, -2.005, 0), TOLERANCE);
        int fourthContainment = box.doContainmentTest(new Vector3Dd(0, 0, 3.1), TOLERANCE);
        int fifthContainment = box.doContainmentTest(new Vector3Dd(1.5, 0, 0), TOLERANCE);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.INSIDE);
        assertThat(secondContainment).isEqualTo(Geometry.LIMIT);
        assertThat(thirdContainment).isEqualTo(Geometry.LIMIT);
        assertThat(fourthContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(fifthContainment).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_cone_when_pointsClassified_then_sideAndCapsAreRespected()
    {
        // 1. Arrange
        // Radius 1 at z = 0, apex at z = 2
        Cone cone = new Cone(1, 0, 2);

        // Action
        int firstContainment = cone.doContainmentTest(new Vector3Dd(0, 0, 1), TOLERANCE);
        int secondContainment = cone.doContainmentTest(new Vector3Dd(0.45, 0, 1), TOLERANCE);
        int thirdContainment = cone.doContainmentTest(new Vector3Dd(0.6, 0, 1), TOLERANCE);
        int fourthContainment = cone.doContainmentTest(new Vector3Dd(0, 0.5, 1), TOLERANCE);
        int fifthContainment = cone.doContainmentTest(new Vector3Dd(0.2, 0, 0), TOLERANCE);
        int sixthContainment = cone.doContainmentTest(new Vector3Dd(0, 0, -0.5), TOLERANCE);
        int seventhContainment = cone.doContainmentTest(new Vector3Dd(0, 0, 2.5), TOLERANCE);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.INSIDE);
        // At z = 1 the radius is 0.5
        assertThat(secondContainment).isEqualTo(Geometry.INSIDE);
        assertThat(thirdContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(fourthContainment).isEqualTo(Geometry.LIMIT);
        assertThat(fifthContainment).isEqualTo(Geometry.LIMIT);
        assertThat(sixthContainment).isEqualTo(Geometry.OUTSIDE);
        assertThat(seventhContainment).isEqualTo(Geometry.OUTSIDE);
    }

    @Test
    void given_cylinder_when_pointsClassified_then_itBehavesAsAStraightTube()
    {
        // 1. Arrange
        Cone cylinder = new Cone(1, 1, 2);

        // Action
        int firstContainment = cylinder.doContainmentTest(new Vector3Dd(0.9, 0, 1.9), TOLERANCE);
        int secondContainment = cylinder.doContainmentTest(new Vector3Dd(0, 1.0, 1), TOLERANCE);
        int thirdContainment = cylinder.doContainmentTest(new Vector3Dd(0.8, 0.8, 1), TOLERANCE);

        // Assert
        assertThat(firstContainment).isEqualTo(Geometry.INSIDE);
        assertThat(secondContainment).isEqualTo(Geometry.LIMIT);
        assertThat(thirdContainment).isEqualTo(Geometry.OUTSIDE);
    }
}
