package vsdk.toolkit.media.solidTexture.from2d;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

/**
The numbers are the ones of the scene files.
*/
class ImageToSolidTextureProjectionMethodsTest
{
    @ParameterizedTest
    @CsvSource({
        "0, PLANAR_MAP",
        "1, SPHERICAL_MAP",
        "2, CYLINDRICAL_MAP",
        "5, TORUS_MAP"
    })
    void given_number_when_fromInt_then_itIsTheOneOfTheConstant(
        int number, ImageToSolidTextureProjectionMethods expected)
    {
        // Action
        final ImageToSolidTextureProjectionMethods type =
            ImageToSolidTextureProjectionMethods.fromInt(number);

        // Assert
        assertThat(type).isEqualTo(expected);
        assertThat(type.value()).isEqualTo(number);
    }

    @ParameterizedTest
    @ValueSource(ints = {-1, 6, 100})
    void given_unknownNumber_when_fromInt_then_defaultIsUsed(int number)
    {
        // Action / Assert
        assertThat(ImageToSolidTextureProjectionMethods.fromInt(number))
            .isEqualTo(ImageToSolidTextureProjectionMethods.PLANAR_MAP);
    }
}
