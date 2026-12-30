package vsdk.toolkit.environment.light;

import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class LightTest
{
    private static final double EPSILON = 1.0e-12;
    private static final ColorRgb EMISSION = new ColorRgb(0.25, 0.5, 0.75);
    private static final Ray ANY_RAY = new Ray(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1));

    static Stream<Light> lights()
    {
        return Stream.of(
            new AmbientLight(EMISSION),
            new DirectionalLight(new Vector3Dd(0, 0, -2), EMISSION),
            new PointLight(new Vector3Dd(1, 2, 3), EMISSION),
            new SpotLight(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 0), EMISSION, 2, 0.9, 0.5));
    }

    static Stream<Light> positionalLights()
    {
        return lights().filter(light -> light instanceof PointLight || light instanceof SpotLight);
    }

    @ParameterizedTest
    @MethodSource("lights")
    void given_aNewLight_when_created_then_itHasItsEmissionAndDefaultIdentity(Light light)
    {
        // 1. Arrange
        final boolean ambient = light instanceof AmbientLight;

        // Action
        final ColorRgb emission = light.getEmission();

        // Assert
        assertThat(emission).isEqualTo(EMISSION);
        assertThat(light.getId()).isZero();
        assertThat(light.getName()).isEmpty();
        assertThat(light.isAmbient()).isEqualTo(ambient);
    }

    @ParameterizedTest
    @MethodSource("lights")
    void given_aModifiedLight_when_copying_then_theCopyIsEqualAndIndependent(Light light)
    {
        // 1. Arrange
        final Vector3Dd position = light.getPosition();
        light.setId(7);
        light.setName("lamp");
        light.setEmission(new ColorRgb(1, 0, 0));

        // Action
        final Light copy = light.copy();
        light.setId(8);
        light.setName("other");
        light.setEmission(EMISSION);
        light.setPosition(new Vector3Dd(9, 9, 9));

        // Assert
        assertThat(copy).isExactlyInstanceOf(light.getClass()).isNotSameAs(light);
        assertThat(copy.getId()).isEqualTo(7);
        assertThat(copy.getName()).isEqualTo("lamp");
        assertThat(copy.getEmission()).isEqualTo(new ColorRgb(1, 0, 0));
        assertThat(copy.getPosition()).isEqualTo(position);
        assertThat(light.getPosition()).isEqualTo(new Vector3Dd(9, 9, 9));
    }

    @Test
    void given_anAmbientLight_when_sampled_then_itHasNoDirectionNorResponse()
    {
        // 1. Arrange
        final Light light = new AmbientLight(EMISSION);

        // Action
        final Light.LightDirection direction = light.getDirectionAndDistance(new Vector3Dd(1, 2, 3));
        final double response = light.evaluateLightResponseFactor(ANY_RAY);

        // Assert
        assertThat(direction.direction()).isEqualTo(new Vector3Dd(0, 0, 0));
        assertThat(direction.maxShadowDistance()).isZero();
        assertThat(response).isZero();
    }

    @Test
    void given_aDirectionalLight_when_sampled_then_itIsOppositeToItsDirectionAndEndless()
    {
        // 1. Arrange
        final Light light = new DirectionalLight(new Vector3Dd(0, 3, -4), EMISSION);

        // Action
        final Light.LightDirection near = light.getDirectionAndDistance(new Vector3Dd(0, 0, 0));
        final Light.LightDirection far = light.getDirectionAndDistance(new Vector3Dd(100, -50, 7));
        final double response = light.evaluateLightResponseFactor(ANY_RAY);

        // Assert
        assertThat(Vector3Dd.distance(near.direction(), new Vector3Dd(0, -0.6, 0.8)))
            .isCloseTo(0, within(EPSILON));
        assertThat(near.maxShadowDistance()).isEqualTo(1e308);
        assertThat(far).isEqualTo(near);
        assertThat(response).isEqualTo(1);
    }

    @ParameterizedTest
    @MethodSource("positionalLights")
    void given_aLightWithPosition_when_sampled_then_theDirectionGoesFromTheSurfaceToTheLight(Light light)
    {
        // 1. Arrange
        final Vector3Dd surfacePoint = new Vector3Dd(1, 5, 7);

        // Action
        final Light.LightDirection direction = light.getDirectionAndDistance(surfacePoint);

        // Assert
        assertThat(Vector3Dd.distance(direction.direction(), new Vector3Dd(0, -0.6, -0.8)))
            .isCloseTo(0, within(EPSILON));
        assertThat(direction.maxShadowDistance()).isCloseTo(5 - VSDK.EPSILON, within(EPSILON));
    }

    @ParameterizedTest
    @MethodSource("positionalLights")
    void given_aLightWithPosition_when_theSurfaceIsAtTheLight_then_thereIsNoDirection(Light light)
    {
        // 1. Arrange
        final Vector3Dd surfacePoint = light.getPosition();

        // Action
        final Light.LightDirection direction = light.getDirectionAndDistance(surfacePoint);

        // Assert
        assertThat(direction.direction()).isEqualTo(new Vector3Dd(0, 0, 0));
        assertThat(direction.maxShadowDistance()).isZero();
    }

    @Test
    void given_aPointLight_when_evaluatingTheResponse_then_itIsNotAttenuated()
    {
        // 1. Arrange
        final Light light = new PointLight(new Vector3Dd(1, 2, 3), EMISSION);

        // Action
        final double response = light.evaluateLightResponseFactor(ANY_RAY);

        // Assert
        assertThat(response).isEqualTo(1);
    }
}
