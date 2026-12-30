package vsdk.toolkit.environment.light;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The cone parameters `radius` and `falloff` are cosines of the angle with the
axis of the spot: full light over the radius, none under the falloff.
*/
class SpotLightTest
{
    private static final double EPSILON = 1.0e-12;

    /// Spot at <0, 0, 5> pointing down
    private static SpotLight spot(double coefficient, double radius, double falloff)
    {
        return new SpotLight(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, 1),
            new ColorRgb(1, 1, 1), coefficient, radius, falloff);
    }

    /// Ray from the surface to the light, forming an angle with its axis
    private static Ray rayAtCosine(double cosine)
    {
        return new Ray(new Vector3Dd(0, 0, 0),
            new Vector3Dd(Math.sqrt(1 - cosine*cosine), 0, cosine));
    }

    @Test
    void given_spotParameters_when_copying_then_theyAreKept()
    {
        // 1. Arrange
        final SpotLight light = spot(3, 0.9, 0.5);

        // Action
        final SpotLight copy = (SpotLight)light.copy();

        // Assert
        assertThat(copy.getPointsAt()).isEqualTo(new Vector3Dd(0, 0, 1));
        assertThat(copy.getCoefficient()).isEqualTo(3);
        assertThat(copy.getRadius()).isEqualTo(0.9);
        assertThat(copy.getFalloff()).isEqualTo(0.5);
    }

    @ParameterizedTest
    @CsvSource({"1, 1", "0.8, 0.64", "0.5, 0.25", "0, 0", "-0.5, 0", "-1, 0"})
    void given_aSpotWithoutCone_when_evaluating_then_onlyTheCoefficientAttenuates(
        double cosine, double expected)
    {
        // 1. Arrange
        final SpotLight light = spot(2, 0, 0);

        // Action
        final double response = light.evaluateLightResponseFactor(rayAtCosine(cosine));

        // Assert
        assertThat(response).isCloseTo(expected, within(EPSILON));
    }

    /// Inside the border of the cone the light follows 3t^2 - 2t^3
    @ParameterizedTest
    @CsvSource({"1, 1", "0.95, 1", "0.8, 1", "0.7, 0.84375", "0.6, 0.5", "0.5, 0.15625",
        "0.4, 0", "0.3, 0"})
    void given_aCone_when_evaluating_then_theBorderIsSmooth(double cosine, double expected)
    {
        // 1. Arrange
        final SpotLight light = spot(0, 0.8, 0.4);

        // Action
        final double response = light.evaluateLightResponseFactor(rayAtCosine(cosine));

        // Assert
        assertThat(response).isCloseTo(expected, within(1.0e-9));
    }

    @ParameterizedTest
    @CsvSource({"0.75, 1", "0.5, 0", "0.25, 0"})
    void given_aConeWithoutBorder_when_evaluating_then_itIsAStep(double cosine, double expected)
    {
        // 1. Arrange
        final SpotLight light = spot(0, 0.5, 0.5);

        // Action
        final double response = light.evaluateLightResponseFactor(rayAtCosine(cosine));

        // Assert
        assertThat(response).isEqualTo(expected);
    }

    @Test
    void given_aSpotPointingAtItself_when_evaluating_then_thereIsNoLight()
    {
        // 1. Arrange
        final SpotLight light = new SpotLight(new Vector3Dd(1, 1, 1), new Vector3Dd(1, 1, 1),
            new ColorRgb(1, 1, 1), 1, 0.5, 0.4);

        // Action
        final double response = light.evaluateLightResponseFactor(rayAtCosine(1));

        // Assert
        assertThat(response).isZero();
    }
}
