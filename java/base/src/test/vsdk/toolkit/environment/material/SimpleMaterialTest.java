package vsdk.toolkit.environment.material;

import java.util.List;
import java.util.function.BiFunction;
import java.util.function.Function;
import java.util.stream.Stream;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.MethodSource;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.junit.jupiter.params.provider.Arguments.arguments;

class SimpleMaterialTest
{
    private static final ColorRgb NEW_COLOR = new ColorRgb(0.91, 0.92, 0.93);

    /** Every attribute has a different value, so that none can be taken for another */
    private static SimpleMaterial createMaterial()
    {
        return new SimpleMaterial(
            "glass",
            new ColorRgb(0.01, 0.02, 0.03),
            new ColorRgb(0.11, 0.12, 0.13),
            new ColorRgb(0.21, 0.22, 0.23),
            new ColorRgb(0.31, 0.32, 0.33),
            new ColorRgb(0.41, 0.42, 0.43),
            true,
            0.5,
            0.6,
            1.7,
            0.8,
            90.0);
    }

    private static List<Object> attributesOf(SimpleMaterial material)
    {
        return List.of(
            material.getName(),
            material.getAmbient(),
            material.getDiffuse(),
            material.getSpecular(),
            material.getEmission(),
            material.getTransmittance(),
            material.isDoubleSided(),
            material.getReflectionCoefficient(),
            material.getRefractionCoefficient(),
            material.getIndexOfRefraction(),
            material.getOpacity(),
            material.getPhongExponent());
    }

    private static <T> Arguments change(
        int position, String name, BiFunction<SimpleMaterial, T, SimpleMaterial> with, T value)
    {
        Function<SimpleMaterial, SimpleMaterial> action = material -> with.apply(material, value);
        return arguments(position, name, action, value);
    }

    private static Stream<Arguments> changes()
    {
        return Stream.of(
            change(0, "name", SimpleMaterial::withName, "wood"),
            change(1, "ambient", SimpleMaterial::withAmbient, NEW_COLOR),
            change(2, "diffuse", SimpleMaterial::withDiffuse, NEW_COLOR),
            change(3, "specular", SimpleMaterial::withSpecular, NEW_COLOR),
            change(4, "emission", SimpleMaterial::withEmission, NEW_COLOR),
            change(5, "transmittance", SimpleMaterial::withTransmittance, NEW_COLOR),
            change(6, "double sided", SimpleMaterial::withDoubleSided, false),
            change(7, "reflection", SimpleMaterial::withReflectionCoefficient, 0.15),
            change(8, "refraction", SimpleMaterial::withRefractionCoefficient, 0.16),
            change(9, "index of refraction", SimpleMaterial::withIndexOfRefraction, 1.33),
            change(10, "opacity", SimpleMaterial::withOpacity, 0.18),
            change(11, "phong exponent", SimpleMaterial::withPhongExponent, 7.0));
    }

    @ParameterizedTest(name = "{1}")
    @MethodSource("changes")
    void given_aMaterial_when_changingAnAttribute_then_onlyThatOneIsDifferentInTheNewMaterial(
        int position, String name, Function<SimpleMaterial, SimpleMaterial> with, Object value)
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();
        List<Object> original = attributesOf(material);

        // Action
        List<Object> changed = attributesOf(with.apply(material));

        // Assert
        assertThat(attributesOf(material)).isEqualTo(original);
        for ( int i = 0; i < original.size(); i++ ) {
            assertThat(changed.get(i)).isEqualTo(i == position ? value : original.get(i));
        }
    }

    @Test
    void given_aMaterial_when_copyingIt_then_anEqualMaterialIsObtained()
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();

        // Action
        Material copy = material.copy();

        // Assert
        assertThat(copy).isNotSameAs(material).isExactlyInstanceOf(SimpleMaterial.class);
        assertThat(attributesOf((SimpleMaterial)copy)).isEqualTo(attributesOf(material));
    }

    @Test
    void given_theShortConstructor_when_creatingAMaterial_then_itNeitherEmitsNorRefracts()
    {
        // 1. Arrange
        ColorRgb black = new ColorRgb(0, 0, 0);

        // Action
        SimpleMaterial material = new SimpleMaterial(
            "plain", NEW_COLOR, NEW_COLOR, NEW_COLOR, false, 0.1, 0.2, 0.3, 4.0);

        // Assert
        assertThat(attributesOf(material)).containsExactly(
            "plain", NEW_COLOR, NEW_COLOR, NEW_COLOR, black, black, false, 0.1, 0.2, 1.0, 0.3, 4.0);
    }

    @Test
    void given_aMaterial_when_readingItsColorsByReference_then_theyAreThoseOfTheCopies()
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();

        // Action / Assert
        assertThat(material.getAmbientReference()).isEqualTo(material.getAmbient());
        assertThat(material.getDiffuseReference()).isEqualTo(material.getDiffuse());
        assertThat(material.getSpecularReference()).isEqualTo(material.getSpecular());
        assertThat(material.getEmissionReference()).isEqualTo(material.getEmission());
        assertThat(material.getTransmittanceReference()).isEqualTo(material.getTransmittance());
    }

    @Test
    void given_aMaterial_when_transformingTheSpace_then_itDoesNotChange()
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();
        Vector3Dd vector = new Vector3Dd(1, 2, 3);

        // Action / Assert
        assertThat(material.translate(vector)).isSameAs(material);
        assertThat(material.rotate(vector)).isSameAs(material);
        assertThat(material.scale(vector)).isSameAs(material);
    }

    @Test
    void given_materials_when_describingThem_then_theNameAndTheSidesAreTold()
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();

        // Action
        String doubleSided = material.toString();
        String singleSided = material.withDoubleSided(false).toString();

        // Assert
        assertThat(doubleSided).startsWith("SimpleMaterial [glass]:").contains("Phong exponent: 90.0", "Double sided");
        assertThat(singleSided).contains("Single sided").doesNotContain("Double sided");
    }
}
