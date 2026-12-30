package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static org.assertj.core.api.Assertions.assertThat;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RayTest.cpp`;
each test method has the name of its cpp test.
*/
class RayTest
{
    @Test
    void CopiesPreserveUnchangedComponents()
    {
        // Action
        Ray original = Ray.fromAffine(new Vector3Dd(-3,0,0), new Vector3Dd(2,0,0), 1);
        final Ray atExit = original.withT(2);
        final Ray shifted = original.withOrigin(new Vector3Dd(-5,0,0));
        final Ray redirected = original.withDirection(new Vector3Dd(4,1,0));
        final Ray copied = Ray.copyOf(original);
        final Ray updated = original.withT(-0.0);

        // Assert
        expectDoubleEq(2, atExit.getDirection().x());
        expectDoubleEq(1, atExit.getOrigin().add(atExit.getDirection().multiply(atExit.getT())).x());
        expectDoubleEq(1, original.getT());
        expectDoubleEq(2, shifted.getDirection().x());
        expectDoubleEq(1, shifted.getT());
        expectDoubleEq(4, redirected.getDirection().x());
        expectDoubleEq(1, redirected.getDirection().y());
        expectDoubleEq(-3, redirected.getOrigin().x());
        expectDoubleEq(1, redirected.getT());
        expectTrue(copied.equals(original));
        expectEq(0, Double.compare(updated.getT(), -0.0));
    }

    @Test
    void ExplicitAffineConstructionPreservesLegacyConstructor()
    {
        // 1. Arrange
        Ray legacy = new Ray(new Vector3Dd(), new Vector3Dd(2,0,0));

        // Action
        Ray affine = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(2,0,0));

        // Assert
        expectDoubleEq(1, legacy.getDirection().x());
        expectDoubleEq(2, affine.getDirection().x());
        expectDoubleEq(0, affine.getT());
    }

    @Test
    void given_twoRays_when_hashed_then_equalRaysHaveTheSameCode()
    {
        // 1. Arrange
        Ray ray = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 2.5);
        Ray same = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 2.5);
        Ray longer = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 3.5);

        // Action
        int code = ray.hashCode();

        // Assert
        assertThat(ray).isEqualTo(same).isNotEqualTo(longer);
        assertThat(same.hashCode()).isEqualTo(code);
        assertThat(longer.hashCode()).isNotEqualTo(code);
    }

    @Test
    void given_aRay_when_convertedToString_then_itsPartsAreShown()
    {
        // 1. Arrange
        Ray ray = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 2.5);

        // Action
        String text = ray.toString();

        // Assert
        assertThat(text).isEqualTo("Ray Origin: <1.00, 2.00, 3.00>; Direction: <0.00, 0.00, 1.00> T: 2.50");
    }
}
