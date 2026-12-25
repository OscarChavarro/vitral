package vsdk.toolkit.media.solidTexture.from2d;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.EnumSource;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.IndexedColorImageHDRUncompressed;
import vsdk.toolkit.media.image.RGBAPixelHDR;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Planar maps over the unit square of the plane xy, with an image of 8 x 4
pixels: the center of the pixel (i, j) is at ((i + 0.5) / 8, (3.5 - j) / 4).
*/
class ImageTextureTest
{
    private static final int WIDTH = 8;
    private static final int HEIGHT = 4;
    private static final double TOLERANCE = 1.0e-6;
    private static final double EPSILON = 1.0e-4;

    private ImageTexture texture;

    @BeforeEach
    void createTexture()
    {
        texture = new ImageTexture();
    }

    private static RGBAPixelHDR pixel(int r, int g, int b, int a)
    {
        final RGBAPixelHDR pixel = new RGBAPixelHDR();
        pixel.r = (char)r;
        pixel.g = (char)g;
        pixel.b = (char)b;
        pixel.a = (char)a;
        return pixel;
    }

    private static ControlledRGBAImageHDRUncompressed emptyImage()
    {
        final ControlledRGBAImageHDRUncompressed image = new ControlledRGBAImageHDRUncompressed();
        image.allocate(WIDTH, HEIGHT);
        image.setImageGradient(new Vector3Dd(1, -1, 0));
        return image;
    }

    /// Red grows 20 levels per column and green 40 levels per row; blue is constant
    private static ControlledRGBAImageHDRUncompressed colorRamps()
    {
        final ControlledRGBAImageHDRUncompressed image = emptyImage();
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                image.setPixel(i, j, pixel(20 * i, 40 * j, 51, 0));
            }
        }
        return image;
    }

    /// The index of the pixel (i, j) is stepX * i + stepY * j; its color is gray
    private static ControlledRGBAImageHDRUncompressed indexRamp(int stepX, int stepY)
    {
        final ControlledRGBAImageHDRUncompressed image = emptyImage();
        final IndexedColorImageHDRUncompressed indexed = new IndexedColorImageHDRUncompressed();
        final RGBAPixelHDR[] colors = new RGBAPixelHDR[256];
        for ( int i = 0; i < 256; i++ ) {
            colors[i] = pixel(i, i, i, 255 - i);
        }
        indexed.allocate(WIDTH, HEIGHT);
        indexed.setColorTable(colors);
        indexed.setColorMapSize(256);
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                indexed.setPixel(i, j, stepX * i + stepY * j);
            }
        }
        image.setIndexedData(indexed);
        return image;
    }

    private static double centerX(double i)
    {
        return (i + 0.5) / WIDTH;
    }

    private static double centerY(double j)
    {
        return (HEIGHT - 0.5 - j) / HEIGHT;
    }

    private ColorRgba colorAt(ControlledRGBAImageHDRUncompressed image, double x, double y)
    {
        final ColorRgba color = new ColorRgba(0, 0, 0, 0);
        texture.imageMap(x, y, 0, image, color, TOLERANCE);
        return color;
    }

    private static void expectLevels(ColorRgba color, double r, double g, double b)
    {
        assertThat(255 * color.getR()).isCloseTo(r, within(EPSILON * 255));
        assertThat(255 * color.getG()).isCloseTo(g, within(EPSILON * 255));
        assertThat(255 * color.getB()).isCloseTo(b, within(EPSILON * 255));
    }

    @Test
    void given_noInterpolation_when_imageMap_then_eachPixelCoversItsCell()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();

        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                // Action
                final ColorRgba center = colorAt(image, centerX(i), centerY(j));
                final ColorRgba corner = colorAt(image, centerX(i + 0.4), centerY(j - 0.4));

                // Assert
                expectLevels(center, 20 * i, 40 * j, 51);
                expectLevels(corner, 20 * i, 40 * j, 51);
            }
        }
    }

    @Test
    void given_previousColor_when_imageMap_then_itIsAdded()
    {
        // 1. Arrange
        final ColorRgba color = new ColorRgba(1, 2, 3, 4);

        // Action
        texture.imageMap(centerX(1), centerY(0), 0, colorRamps(), color, TOLERANCE);

        // Assert
        expectLevels(color, 255 + 20, 2 * 255, 3 * 255 + 51);
        assertThat(color.getA()).isEqualTo(4);
    }

    @Test
    void given_indexedImage_when_imageMap_then_colorTableIsUsed()
    {
        // Action
        final ColorRgba color = colorAt(indexRamp(3, 50), centerX(5), centerY(2));

        // Assert
        expectLevels(color, 115, 115, 115);
        assertThat(255 * color.getA()).isCloseTo(140, within(EPSILON));
    }

    @Test
    void given_pointOutOfAnImageUsedOnce_when_mapped_then_itIsWhiteWithoutBumps()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();
        image.setOnceFlag(true);
        final Vector3Dd normal = new Vector3Dd(0, 0.6, 0.8);

        // Action
        final ColorRgba color = colorAt(image, 1.5, 0.5);
        final Vector3Dd bumped = texture.bumpMap(1.5, 0.5, 0, image, 3, normal, TOLERANCE);
        final int material =
            texture.materialMap(new Vector3Dd(1.5, 0.5, 0), null, image, 4, TOLERANCE);

        // Assert
        expectLevels(color, 255, 255, 255);
        assertThat(color.getA()).isEqualTo(1.0);
        assertThat(bumped).isEqualTo(normal);
        assertThat(material).isZero();
    }

    @ParameterizedTest
    @EnumSource
    void given_constantImage_when_interpolated_then_itsColorIsKept(
        ImageToSolidTextureInterpolationTypes type)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = emptyImage();
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                image.setPixel(i, j, pixel(100, 150, 200, 0));
            }
        }
        image.setInterpolationType(type);

        for ( double t = 0.03; t < 1.0; t += 0.11 ) {
            // Action
            final ColorRgba color = colorAt(image, t, 1 - t * t);

            // Assert
            expectLevels(color, 100, 150, 200);
        }
    }

    /**
    A bilinear interpolation reproduces a linear function: the red level is 20
    per column, with the pixel i at the column coordinate i, and the green one
    changes 40 levels per row.
    */
    @Test
    void given_linearImage_when_biLinear_then_itIsReproducedInsideTheImage()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();
        image.setInterpolationType(ImageToSolidTextureInterpolationTypes.BI_LINEAR);
        final double reference = 255 * colorAt(image, 0.4, 0.5 - 0.01).getG();

        for ( double t = 0.02; t < 0.49; t += 0.05 ) {
            // Action
            final ColorRgba color = colorAt(image, 2 * t * 0.85, 0.5 - t);

            // Assert
            assertThat(255 * color.getR()).isCloseTo(20 * WIDTH * 2 * t * 0.85, within(1.0e-3));
            assertThat(255 * color.getG() - reference)
                .isCloseTo(40 * HEIGHT * (t - 0.01), within(1.0e-3));
        }
    }

    /// At the center of four pixels all of them have the same weight
    @ParameterizedTest
    @EnumSource(names = {"BI_LINEAR", "NORMALIZED_DIST"})
    void given_pointAmongFourPixels_when_interpolated_then_itIsTheirAverage(
        ImageToSolidTextureInterpolationTypes type)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = indexRamp(4, 20);
        image.setInterpolationType(type);

        // Action
        // Columns 3 and 4, rows 1 and 2
        final ColorRgba color = colorAt(image, 3.5 / WIDTH, (HEIGHT - 2.5) / HEIGHT);

        // Assert
        final double average = (32 + 36 + 52 + 56) / 4.0;
        assertThat(255 * color.getR()).isCloseTo(average, within(0.01));
        assertThat(255 * color.getA()).isCloseTo(255 - average, within(0.01));
    }

    @Test
    void given_pointNextToAPixel_when_normalizedDistance_then_itDominates()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();
        image.setInterpolationType(ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST);

        // Action
        final ColorRgba color =
            colorAt(image, (3 + 1.0e-4) / WIDTH, (HEIGHT - 2 - 1.0e-4) / HEIGHT);

        // Assert
        // The four rows and columns around (3, 2) are 3 and 4, 1 and 2
        assertThat(255 * color.getR()).isCloseTo(60, within(0.01));
        assertThat(255 * color.getG()).isCloseTo(40, within(0.01));
    }

    @ParameterizedTest
    @CsvSource({"256, 23", "10, 3", "23, 0", "24, 23", "1, 0", "0, -1"})
    void given_indexedMaterials_when_materialMap_then_indexIsRepeated(
        int numberOfMaterials, int expected)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = indexRamp(1, 10);

        // Action
        final int material = texture.materialMap(new Vector3Dd(centerX(3), centerY(2), 0),
            null, image, numberOfMaterials, TOLERANCE);

        // Assert
        assertThat(material).isEqualTo(expected);
    }

    @ParameterizedTest
    @EnumSource(names = {"BI_LINEAR", "NORMALIZED_DIST"})
    void given_interpolatedMaterials_when_materialMap_then_indexIsRounded(
        ImageToSolidTextureInterpolationTypes type)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = indexRamp(0, 0);
        image.getIndexedData().setPixel(3, 1, 7);
        image.getIndexedData().setPixel(4, 1, 7);
        image.getIndexedData().setPixel(3, 2, 7);
        image.setInterpolationType(type);

        // Action
        // The average of the four pixels is 21 / 4
        final int material = texture.materialMap(
            new Vector3Dd(3.5 / WIDTH, (HEIGHT - 2.5) / HEIGHT, 0), null, image, 256, TOLERANCE);

        // Assert
        assertThat(material).isEqualTo(5);
    }

    @Test
    void given_textureTransformation_when_materialMap_then_pointIsMovedToTheTexture()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = indexRamp(1, 10);
        final Vector3Dd point = new Vector3Dd(10 * centerX(6), 4 * centerY(1), 0);

        // Action
        final int material = texture.materialMap(point,
            new Matrix4x4d().scale(0.1, 0.25, 1.0), image, 256, TOLERANCE);

        // Assert
        assertThat(material).isEqualTo(16);
    }

    @ParameterizedTest
    @CsvSource({
        "0, 1, 0", "0, -1, 0", "1, 0, 0", "0, 0, -1", "0.6, 0.8, 0", "0.48, -0.6, 0.64"
    })
    void given_flatHeights_when_bumpMap_then_normalIsKept(double x, double y, double z)
    {
        // 1. Arrange
        final Vector3Dd normal = new Vector3Dd(x, y, z);
        final ControlledRGBAImageHDRUncompressed flat = indexRamp(0, 0);

        // Action
        final Vector3Dd bumped =
            texture.bumpMap(0.3, 0.6, 0, flat, 5, normal, TOLERANCE);
        final Vector3Dd withoutAmount =
            texture.bumpMap(0.3, 0.6, 0, colorRamps(), 0, normal, TOLERANCE);

        // Assert
        assertThat(bumped.subtract(normal).length()).isCloseTo(0.0, within(1.0e-12));
        assertThat(withoutAmount.subtract(normal).length()).isCloseTo(0.0, within(1.0e-12));
    }

    /**
    Three samples of the heights, on two rows and two columns, are a plane whose
    inclination is the one of the normal: a height step d between rows turns it
    by atan(d), whatever the normal is.
    */
    @ParameterizedTest
    @CsvSource({"0, 1, 0", "0, -1, 0", "1, 0, 0", "0.48, -0.6, 0.64"})
    void given_slopeBetweenRows_when_bumpMap_then_normalTurnsItsAngle(double x, double y, double z)
    {
        // 1. Arrange
        final Vector3Dd normal = new Vector3Dd(x, y, z);
        final ControlledRGBAImageHDRUncompressed indices = indexRamp(0, 2);
        indices.setUseColorFlag(false);
        final ControlledRGBAImageHDRUncompressed colors = emptyImage();
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                colors.setPixel(i, j, pixel(0, 51 * j, 0, 0));
            }
        }

        // Action
        final Vector3Dd byIndex = texture.bumpMap(
            centerX(3), centerY(1), 0, indices, 0.25, normal, TOLERANCE);
        final Vector3Dd[] byColor = {normal};
        texture.bumpMap(centerX(3), centerY(1), 0, colors, 2.0, byColor, TOLERANCE);

        // Assert
        assertThat(byIndex.length()).isCloseTo(1.0, within(1.0e-12));
        assertThat(byIndex.dotProduct(normal)).isCloseTo(Math.cos(Math.atan(0.5)), within(1.0e-9));
        // The luminance of green is 0.587, and the step is 1/5 of its range
        assertThat(byColor[0].dotProduct(normal))
            .isCloseTo(Math.cos(Math.atan(2.0 * 0.587 / 5)), within(1.0e-9));
    }

    /// The interpolation center of the pixel (i, j) is at (i / 8, 1 - (j + 1) / 4)
    @ParameterizedTest
    @EnumSource(names = {"NEAREST_NEIGHBOR", "CUBIC_SPLINE", "BI_LINEAR"})
    void given_centerOfAPixel_when_interpolated_then_itIsItsColor(
        ImageToSolidTextureInterpolationTypes type)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();
        image.setInterpolationType(type);

        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                // Action
                final ColorRgba color = colorAt(
                    image, (double)i / WIDTH, (HEIGHT - 1.0 - j) / HEIGHT);

                // Assert
                expectLevels(color, 20 * i, 40 * j, 51);
            }
        }
    }

    @ParameterizedTest
    @CsvSource({"3.4, 2.4, 3, 2", "3.6, 2.4, 4, 2", "3.4, 2.6, 3, 3", "2.9, 1.1, 3, 1"})
    void given_pointBetweenPixels_when_nearestNeighbor_then_theClosestOneIsTaken(
        double column, double row, int expectedColumn, int expectedRow)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = colorRamps();
        image.setInterpolationType(ImageToSolidTextureInterpolationTypes.NEAREST_NEIGHBOR);

        // Action
        final ColorRgba color = colorAt(
            image, column / WIDTH, (HEIGHT - 1.0 - row) / HEIGHT);

        // Assert
        expectLevels(color, 20 * expectedColumn, 40 * expectedRow, 51);
    }

    /**
    A Catmull-Rom spline reproduces linear functions, and at the middle of a
    step it is halfway.
    */
    @Test
    void given_innerPoint_when_cubicSpline_then_rampsAndStepsAreInterpolated()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed ramps = colorRamps();
        final ControlledRGBAImageHDRUncompressed step = emptyImage();
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                step.setPixel(i, j, pixel(i < 4 ? 0 : 200, 0, 0, 0));
            }
        }
        ramps.setInterpolationType(ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE);
        step.setInterpolationType(ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE);

        // Action
        final ColorRgba onRamp = colorAt(ramps, 3.3 / WIDTH, (HEIGHT - 1.0 - 1.25) / HEIGHT);
        final ColorRgba onStep = colorAt(step, 3.5 / WIDTH, (HEIGHT - 1.0 - 1.25) / HEIGHT);
        final ColorRgba beforeStep = colorAt(step, 2.5 / WIDTH, (HEIGHT - 1.0 - 1.25) / HEIGHT);

        // Assert
        expectLevels(onRamp, 66, 50, 51);
        expectLevels(onStep, 100, 0, 0);
        // The spline goes under zero there, and colors are not negative
        expectLevels(beforeStep, 0, 0, 0);
    }

    @ParameterizedTest
    @CsvSource({"31, 256, 31", "255, 256, 255", "31, 10, 1", "0, 256, 0"})
    void given_colorImage_when_materialMap_then_redLevelIsTheMaterial(
        int red, int numberOfMaterials, int expected)
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = emptyImage();
        image.setPixel(3, 2, pixel(red, 99, 99, 0));

        // Action
        final int material = texture.materialMap(new Vector3Dd(centerX(3), centerY(2), 0),
            null, image, numberOfMaterials, TOLERANCE);

        // Assert
        assertThat(material).isEqualTo(expected);
    }

    /// The weights of the luminance are those of Rec. 601: they add up to 1
    @ParameterizedTest
    @CsvSource({"51, 0, 0, 0.299", "0, 51, 0, 0.587", "0, 0, 51, 0.114", "51, 51, 51, 1.0"})
    void given_coloredSlope_when_bumpMap_then_heightIsTheLuminance(
        int r, int g, int b, double weight)
    {
        // 1. Arrange
        final Vector3Dd normal = new Vector3Dd(0, 1, 0);
        final ControlledRGBAImageHDRUncompressed colors = emptyImage();
        for ( int j = 0; j < HEIGHT; j++ ) {
            for ( int i = 0; i < WIDTH; i++ ) {
                colors.setPixel(i, j, pixel(r * j, g * j, b * j, 0));
            }
        }

        // Action
        final Vector3Dd bumped = texture.bumpMap(
            centerX(3), centerY(1), 0, colors, 2.0, normal, TOLERANCE);

        // Assert
        assertThat(bumped.dotProduct(normal))
            .isCloseTo(Math.cos(Math.atan(2.0 * weight / 5)), within(1.0e-9));
    }

    /// At the borders of the image the neighbor samples are taken from the other side
    @Test
    void given_bordersOfTheImage_when_bumpMap_then_heightsAreRepeated()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed columns = indexRamp(1, 0);
        columns.setUseColorFlag(false);
        final ControlledRGBAImageHDRUncompressed rows = indexRamp(0, 2);
        rows.setUseColorFlag(false);
        final Vector3Dd normal = new Vector3Dd(0, 1, 0);

        // Action
        // Heights 0 (column 0), 7 (column -1) and 1 (column 1)
        final Vector3Dd left = texture.bumpMap(
            centerX(0), centerY(1), 0, columns, 1.0, normal, TOLERANCE);
        // Heights 6 (row 3) and 0 (row 4)
        final Vector3Dd bottom = texture.bumpMap(
            centerX(3), centerY(3), 0, rows, 0.25, normal, TOLERANCE);

        // Assert
        // The plane through (0, 0, 0), (0, 7, 1) and (1, 1, 1): y = 7 z - 6 x
        assertThat(left.y()).isCloseTo(1 / Math.sqrt(1.0 + 49 + 36), within(1.0e-9));
        // The plane has a slope of (6 - 0) / 4
        assertThat(bottom.y()).isCloseTo(Math.cos(Math.atan(1.5)), within(1.0e-9));
    }
}
