package vsdk.toolkit.media.solidTexture.from2d;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

/**
The numbers are the ones of the scene files.
*/
class ImageToSolidTextureInterpolationTypesTest
{
    @ParameterizedTest
    @CsvSource({
        "0, NO_INTERPOLATION",
        "1, NEAREST_NEIGHBOR",
        "2, BI_LINEAR",
        "3, CUBIC_SPLINE",
        "4, NORMALIZED_DIST"
    })
    void given_number_when_fromInt_then_itIsTheOneOfTheConstant(
        int number, ImageToSolidTextureInterpolationTypes expected)
    {
        // Action
        final ImageToSolidTextureInterpolationTypes type =
            ImageToSolidTextureInterpolationTypes.fromInt(number);

        // Assert
        assertThat(type).isEqualTo(expected);
        assertThat(type.value()).isEqualTo(number);
    }

    @ParameterizedTest
    @ValueSource(ints = {-1, 6, 100})
    void given_unknownNumber_when_fromInt_then_defaultIsUsed(int number)
    {
        // Action / Assert
        assertThat(ImageToSolidTextureInterpolationTypes.fromInt(number))
            .isEqualTo(ImageToSolidTextureInterpolationTypes.NO_INTERPOLATION);
    }
}
