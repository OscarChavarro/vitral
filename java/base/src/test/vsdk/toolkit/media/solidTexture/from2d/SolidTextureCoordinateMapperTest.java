package vsdk.toolkit.media.solidTexture.from2d;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The image is of 8 x 4 pixels. The column grows with the first coordinate of the
projection and the row decreases with the second one, as the rows are stored
from the top; the expected values are fractions of the width and of the height.
*/
class SolidTextureCoordinateMapperTest
{
    private static final int WIDTH = 8;
    private static final int HEIGHT = 4;
    private static final double TOLERANCE = 1.0e-6;

    private ControlledRGBAImageHDRUncompressed image;

    @BeforeEach
    void createImage()
    {
        image = new ControlledRGBAImageHDRUncompressed();
        image.allocate(WIDTH, HEIGHT);
    }

    private void expectMapped(double x, double y, double z, double column, double height)
    {
        final double[] u = {-100};
        final double[] v = {-100};

        final boolean isOutside =
            new SolidTextureCoordinateMapper().map(x, y, z, image, u, v, TOLERANCE);

        assertThat(isOutside).isFalse();
        // Both ends of each axis are the same place, as the image repeats itself
        assertThat(Math.IEEEremainder(u[0] - column * WIDTH, WIDTH))
            .isCloseTo(0.0, within(3 * TOLERANCE));
        assertThat(Math.IEEEremainder(v[0] - (1 - height) * HEIGHT, HEIGHT))
            .isCloseTo(0.0, within(3 * TOLERANCE));
        assertThat(u[0]).isBetween(0.0, (double)WIDTH);
        assertThat(v[0]).isBetween(0.0, (double)HEIGHT);
    }

    private boolean isOutside(double x, double y, double z)
    {
        return new SolidTextureCoordinateMapper()
            .map(x, y, z, image, new double[1], new double[1], TOLERANCE);
    }

    /// The positive axis of the gradient is the column, the negative one the row
    @ParameterizedTest
    @CsvSource({
        "1, -1, 0, 0.25, 0.75, 9.0",
        "0, 1, -1, 9.0, 0.25, 0.75",
        "-1, 0, 1, 0.75, 9.0, 0.25",
        "1, 0, -1, 3.25, 9.0, 5.75",
        "0, -1, 1, 9.0, -3.25, -2.75",
        "-1, 1, 0, -0.25, -0.75, 9.0"
    })
    void given_planarMap_when_map_then_gradientSelectsTheAxes(
        double gradientX, double gradientY, double gradientZ, double x, double y, double z)
    {
        // 1. Arrange
        image.setImageGradient(new Vector3Dd(gradientX, gradientY, gradientZ));

        // Action / Assert
        expectMapped(x, y, z, 0.25, 0.75);
    }

    @ParameterizedTest
    @CsvSource({
        "1, -1, 0, 0.5, 0.5, 7.0, false",
        "1, -1, 0, -0.1, 0.5, 0.5, true",
        "1, -1, 0, 1.1, 0.5, 0.5, true",
        "1, -1, 0, 0.5, -0.1, 0.5, true",
        "1, -1, 0, 0.5, 1.1, 0.5, true",
        "0, 1, -1, 7.0, 0.5, 0.5, false",
        "0, 1, -1, 0.5, 0.5, -0.1, true",
        "0, 1, -1, 0.5, 0.5, 1.1, true"
    })
    void given_planarMapUsedOnce_when_map_then_onlyTheUnitSquareIsCovered(
        double gradientX, double gradientY, double gradientZ,
        double x, double y, double z, boolean expected)
    {
        // 1. Arrange
        image.setImageGradient(new Vector3Dd(gradientX, gradientY, gradientZ));
        image.setOnceFlag(true);

        // Action / Assert
        assertThat(isOutside(x, y, z)).isEqualTo(expected);
    }

    /// Longitude from the x axis towards z, latitude from the south pole; any radius
    @ParameterizedTest
    @CsvSource({
        "1, 0, 0, 0.0, 0.5",
        "0, 0, 1, 0.25, 0.5",
        "0, 0, -5, 0.75, 0.5",
        "-1, 0, 0, 0.5, 0.5",
        "-1, 1, 0, 0.5, 0.75",
        "-2, 0, 2, 0.375, 0.5",
        "-2, 0, -2, 0.625, 0.5",
        "1, 1, 0, 0.0, 0.75",
        "0, -1, 1, 0.25, 0.25",
        "0, 1, 0, 0.0, 1.0",
        "0, -3, 0, 0.0, 0.0"
    })
    void given_sphericalMap_when_map_then_coordinatesAreLongitudeAndLatitude(
        double x, double y, double z, double longitude, double latitude)
    {
        // 1. Arrange
        image.setMapType(ImageToSolidTextureProjectionMethods.SPHERICAL_MAP);

        // Action / Assert
        expectMapped(x, y, z, longitude, latitude);
    }

    @ParameterizedTest
    @CsvSource({
        "1, 0.5, 0, 0.0, 0.5",
        "-3, 0.25, 0, 0.5, 0.25",
        "0, 0.75, 2, 0.25, 0.75",
        "0, 0.25, -2, 0.75, 0.25",
        "1, 1.5, 1, 0.125, 0.5",
        "1, -0.25, 1, 0.125, 0.75"
    })
    void given_cylindricalMap_when_map_then_coordinatesAreAngleAndHeight(
        double x, double y, double z, double angle, double height)
    {
        // 1. Arrange
        image.setMapType(ImageToSolidTextureProjectionMethods.CYLINDRICAL_MAP);

        // Action / Assert
        expectMapped(x, y, z, angle, height);
    }

    @Test
    void given_cylindricalMapUsedOnce_when_map_then_onlyUnitHeightIsCovered()
    {
        // 1. Arrange
        image.setMapType(ImageToSolidTextureProjectionMethods.CYLINDRICAL_MAP);
        image.setOnceFlag(true);

        // Action / Assert
        assertThat(isOutside(1, 0.5, 0)).isFalse();
        assertThat(isOutside(1, -0.5, 0)).isTrue();
        assertThat(isOutside(1, 1.5, 0)).isTrue();
    }

    /**
    Torus around the y axis with a center circle of radius 2. The first angle
    goes around the axis and the second one around the tube, from its inner
    side and through its lower side. On the center circle it is taken as zero.
    */
    @ParameterizedTest
    @CsvSource({
        "3, 0, 0, 0.0, 0.5",
        "0, 0, 3, 0.25, 0.5",
        "0, 0, -3, 0.75, 0.5",
        "-3, 0, 0, 0.5, 0.5",
        "2, -1, 0, 0.0, 0.25",
        "0, 1, 2, 0.25, 0.75",
        "1, 0, 0, 0.0, 0.0",
        "2, 0, 0, 0.0, 0.0",
        "0, 0, 2, 0.25, 0.0"
    })
    void given_torusMap_when_map_then_coordinatesAreItsTwoAngles(
        double x, double y, double z, double around, double tube)
    {
        // 1. Arrange
        image.setMapType(ImageToSolidTextureProjectionMethods.TORUS_MAP);
        image.setImageGradient(new Vector3Dd(2, 0, 0));

        // Action / Assert
        expectMapped(x, y, z, around, tube);
    }

    @ParameterizedTest
    @CsvSource({"SPHERICAL_MAP, 0", "CYLINDRICAL_MAP, 0", "CYLINDRICAL_MAP, 0.5", "TORUS_MAP, 0.5"})
    void given_pointWithoutProjection_when_map_then_itIsOutside(
        ImageToSolidTextureProjectionMethods type, double y)
    {
        // 1. Arrange
        image.setMapType(type);
        image.setImageGradient(new Vector3Dd(2, 0, 0));

        // Action / Assert
        assertThat(isOutside(0, y, 0)).isTrue();
    }
}
