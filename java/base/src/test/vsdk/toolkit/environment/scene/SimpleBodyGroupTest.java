package vsdk.toolkit.environment.scene;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class SimpleBodyGroupTest
{
    private static final double TOLERANCE = 1e-9;

    private static SimpleBody bodyAt(Geometry geometry, double x, double y, double z)
    {
        SimpleBody body = new SimpleBody();
        body.setGeometry(geometry);
        body.setPosition(new Vector3Dd(x, y, z));
        return body;
    }

    private static Ray downwardRay(double x, double y)
    {
        return new Ray(new Vector3Dd(x, y, 10), new Vector3Dd(0, 0, -1));
    }

    @Test
    void given_aNewGroup_when_read_then_isEmptyAndPlacedAtTheOrigin()
    {
        // 1. Arrange
        SimpleBodyGroup group = new SimpleBodyGroup();

        // Action
        Vector3Dd corner = group.getTransformationMatrix().multiply(new Vector3Dd(1, 2, 3));
        double[] minMax = group.getMinMax();
        Ray hit = group.doIntersectionFirstHit(downwardRay(0, 0));

        // Assert
        assertThat(group.getBodies()).isEmpty();
        assertThat(group.getName()).isNull();
        assertThat(corner).isEqualTo(new Vector3Dd(1, 2, 3));
        assertThat(minMax[0]).isGreaterThan(minMax[3]);
        assertThat(hit).isNull();
    }

    @Test
    void given_aPlacement_when_set_then_theTransformationScalesRotatesAndTranslates()
    {
        // 1. Arrange
        SimpleBodyGroup group = new SimpleBodyGroup();
        Matrix4x4d quarterTurn = new Matrix4x4d().axisRotation(Math.PI / 2, 0, 0, 1);

        // Action
        group.setName("wheels");
        group.setScale(new Vector3Dd(2, 1, 1));
        group.setRotation(quarterTurn.withTranslation(new Vector3Dd(7, 7, 7)));
        group.setRotationInverse(quarterTurn.inverse());
        group.setPosition(new Vector3Dd(0, 0, 5));
        Vector3Dd moved = group.getTransformationMatrix().multiply(new Vector3Dd(1, 0, 0));

        // Assert
        assertThat(group.getName()).isEqualTo("wheels");
        assertThat(group.getScale()).isEqualTo(new Vector3Dd(2, 1, 1));
        assertThat(group.getPosition()).isEqualTo(new Vector3Dd(0, 0, 5));
        // The translation of the rotation matrix is discarded
        assertThat(group.getRotation().extractTranslation()).isEqualTo(new Vector3Dd(0, 0, 0));
        assertThat(group.getRotationInverse().multiply(new Vector3Dd(0, 1, 0))
            .subtract(new Vector3Dd(1, 0, 0)).length()).isLessThan(TOLERANCE);
        assertThat(moved.subtract(new Vector3Dd(0, 2, 5)).length()).isLessThan(TOLERANCE);
    }

    @Test
    void given_bodiesPlacedInsideTheGroup_when_intersected_then_hitsThemWhereTheyAre()
    {
        // 1. Arrange
        SimpleBodyGroup group = new SimpleBodyGroup();
        group.getBodies().add(bodyAt(new Sphere(1), 5, 0, 0));
        group.getBodies().add(bodyAt(new Sphere(1), 5, 0, 4));

        // Action
        Ray overTheBodies = group.doIntersectionFirstHit(downwardRay(5, 0));
        Ray overTheOrigin = group.doIntersectionFirstHit(downwardRay(0, 0));

        // Assert
        assertThat(overTheBodies.getT()).isCloseTo(5, within(TOLERANCE));
        assertThat(overTheBodies.getOrigin()).isEqualTo(new Vector3Dd(5, 0, 10));
        assertThat(overTheOrigin).isNull();
    }

    @Test
    void given_aScaledRotatedAndMovedGroup_when_intersected_then_distanceIsInWorldUnits()
    {
        // 1. Arrange
        Matrix4x4d quarterTurn = new Matrix4x4d().axisRotation(Math.PI / 2, 0, 0, 1);
        SimpleBodyGroup group = new SimpleBodyGroup();
        group.getBodies().add(bodyAt(new Sphere(1), 2, 0, 0));
        group.setScale(new Vector3Dd(2, 2, 3));
        group.setRotation(quarterTurn);
        group.setRotationInverse(quarterTurn.inverse());
        group.setPosition(new Vector3Dd(10, 0, 1));

        // Action
        // Center of the body in the world: (2, 0, 0) -> (4, 0, 0) -> (0, 4, 0) -> (10, 4, 1)
        Ray hit = group.doIntersectionFirstHit(downwardRay(10, 4));
        Ray miss = group.doIntersectionFirstHit(downwardRay(14, 0));

        // Assert
        assertThat(hit.getT()).isCloseTo(10 - (1 + 3), within(TOLERANCE));
        assertThat(miss).isNull();
    }

    @Test
    void given_aGroupScaleThatIsNotInvertible_when_intersected_then_returnsNull()
    {
        // 1. Arrange
        SimpleBodyGroup flat = new SimpleBodyGroup();
        flat.getBodies().add(bodyAt(new Sphere(1), 0, 0, 0));
        Vector3Dd[] scales = { new Vector3Dd(0, 1, 1), new Vector3Dd(1, 0, 1), new Vector3Dd(1, 1, 0) };

        for ( Vector3Dd scale : scales ) {
            // Action
            flat.setScale(scale);
            Ray hit = flat.doIntersectionFirstHit(downwardRay(0, 0));

            // Assert
            assertThat(hit).as(scale.toString()).isNull();
        }
    }

    @Test
    void given_placedBodies_when_boundsAreRequested_then_encloseThemInGroupCoordinates()
    {
        // 1. Arrange
        SimpleBodyGroup group = new SimpleBodyGroup();
        SimpleBody box = bodyAt(new Box(2, 2, 2), 10, 0, 0);
        box.setScale(new Vector3Dd(3, 1, 1));
        box.setRotation(new Matrix4x4d().axisRotation(Math.PI / 2, 0, 0, 1));
        group.getBodies().add(bodyAt(new Sphere(1), -5, 0, 0));
        group.getBodies().add(box);
        group.getBodies().add(new SimpleBody());
        group.setPosition(new Vector3Dd(100, 100, 100));

        // Action
        double[] minMax = group.getMinMax();

        // Assert
        assertThat(minMax).containsExactly(new double[] { -6, -3, -1, 11, 3, 1 }, within(TOLERANCE));
    }

    @Test
    void given_aShearedBody_when_boundsAreRequested_then_usesItsAffinePlacement()
    {
        // 1. Arrange
        Matrix4x4d shear = Matrix4x4d.identityMatrix().withVal(0, 1, 1);
        Matrix4x4d shearInverse = Matrix4x4d.identityMatrix().withVal(0, 1, -1);
        SimpleBodyGroup group = new SimpleBodyGroup();
        SimpleBody body = bodyAt(new Box(2, 2, 2), 0, 0, 0);
        AffinePlacementStatus placed = body.setAffinePlacement(shear, shearInverse);
        group.getBodies().add(body);

        // Action
        double[] minMax = group.getMinMax();

        // Assert
        assertThat(placed).isEqualTo(AffinePlacementStatus.Valid);
        assertThat(minMax).containsExactly(new double[] { -2, -1, -1, 2, 1, 1 }, within(TOLERANCE));
    }
}
