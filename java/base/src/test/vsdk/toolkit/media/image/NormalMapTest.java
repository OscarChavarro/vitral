package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.memoryManagement.CountingArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Reference: [BLIN1978b] Blinn, "Simulation of wrinkled surfaces".
*/
class NormalMapTest
{
    private static final Vector3Dd UNIT_SCALE = new Vector3Dd(1, 1, 1);

    private static void expectVector(Vector3Dd actual, Vector3Dd expected)
    {
        assertThat(actual.subtract(expected).length()).isCloseTo(0.0, within(1.0e-12));
    }

    /// Height field with the same slope everywhere, in gray levels per pixel
    private static IndexedColorImageUncompressed plane(
        int width, int height, int slopeX, int slopeY)
    {
        final IndexedColorImageUncompressed image = new IndexedColorImageUncompressed();
        image.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                image.putPixel(x, y, 100 + slopeX * x + slopeY * y);
            }
        }
        return image;
    }

    private static NormalMap mapOf(Vector3Dd... normals)
    {
        final NormalMap map = new NormalMap();
        map.init(normals.length, 1);
        for ( int i = 0; i < normals.length; i++ ) {
            map.putNormal(i, 0, normals[i]);
        }
        return map;
    }

    @Test
    void given_positionsOutOfTheMap_when_used_then_theyAreIgnored()
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();
        map.init(2, 3);
        final Vector3Dd normal = new Vector3Dd(1, 2, 3);
        map.putNormal(1, 2, normal);

        // Action
        map.putNormal(-1, 0, normal);
        map.putNormal(0, -1, normal);
        map.putNormal(2, 0, normal);
        map.putNormal(0, 3, normal);

        // Assert
        assertThat(map.getNormal(-1, 0)).isNull();
        assertThat(map.getNormal(0, -1)).isNull();
        assertThat(map.getNormal(2, 0)).isNull();
        assertThat(map.getNormal(0, 3)).isNull();
        assertThat(map.getNormal(1, 2)).isEqualTo(normal);
        assertThat(map.getNormal(0, 0)).isEqualTo(new Vector3Dd());
        assertThat(map.getNormal(1, 0)).isEqualTo(new Vector3Dd());
        assertThat(map.getNormal(0, 2)).isEqualTo(new Vector3Dd());
    }

    @Test
    void given_negativeSize_when_init_then_itIsReported()
    {
        // Action / Assert
        assertThat(new NormalMap().init(-1, 2)).isFalse();
    }

    /// The normal (i, j) of a 2 x 2 map is at (i / 2, j / 2), and the map is periodic
    @ParameterizedTest
    @CsvSource({
        "0.0,  0.0,  0.0, 0.0",
        "0.5,  0.0,  1.0, 0.0",
        "0.0,  0.5,  0.0, 1.0",
        "0.25, 0.0,  0.5, 0.0",
        "0.75, 0.0,  0.5, 0.0",
        "0.25, 0.25, 0.5, 0.5",
        "0.5,  0.125, 1.0, 0.25",
        "-1.5, 2.5,  1.0, 1.0"
    })
    void given_position_when_getNormal_then_neighborsAreWeighted(
        double x, double y, double expectedX, double expectedY)
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();
        map.init(2, 2);
        for ( int j = 0; j < 2; j++ ) {
            for ( int i = 0; i < 2; i++ ) {
                map.putNormal(i, j, new Vector3Dd(i, j, 1));
            }
        }

        // Action
        final Vector3Dd normal = map.getNormal(x, y);

        // Assert
        expectVector(normal, new Vector3Dd(expectedX, expectedY, 1));
    }

    /**
    A plane of slope s along x has the normal (-s, 0, 1). The y axis of the
    normals points up while the one of the image points down, so the second
    slope has the opposite sign.
    */
    @ParameterizedTest
    @CsvSource({"0, 0, 1.0", "10, 0, 1.0", "0, 10, 1.0", "-7, 5, 1.0", "10, 5, 0.5"})
    void given_planeHeights_when_importBumpMap_then_allNormalsAreTheOneOfThePlane(
        int slopeX, int slopeY, double scaleZ)
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();
        final Vector3Dd scale = new Vector3Dd(1, 1, scaleZ);
        final Vector3Dd expected =
            new Vector3Dd(-slopeX / 255.0, slopeY / 255.0, scaleZ).normalized();

        // Action
        final Vector3Dd used = map.importBumpMap(plane(6, 5, slopeX, slopeY), scale);

        // Assert
        assertThat(used).isEqualTo(scale);
        assertThat(map.getBumpMapScale()).isEqualTo(scale);
        for ( int y = 0; y < 5; y++ ) {
            for ( int x = 0; x < 6; x++ ) {
                expectVector(map.getNormal(x, y), expected);
            }
        }
    }

    @ParameterizedTest
    @CsvSource({
        "8, 4, 0.0, 1.0, 1.0, 2.0, 1.0",
        "4, 8, 1.0, 0.0, 1.0, 1.0, 2.0",
        "5, 5, 1.0, 1.0, -1.0, 1.0, 1.0"
    })
    void given_invalidScale_when_importBumpMap_then_itFollowsTheImageProportions(
        int width, int height, double scaleX, double scaleY, double scaleZ,
        double expectedX, double expectedY)
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();

        // Action
        final Vector3Dd used = map.importBumpMap(
            plane(width, height, 1, 1), new Vector3Dd(scaleX, scaleY, scaleZ));

        // Assert
        assertThat(used).isEqualTo(new Vector3Dd(expectedX, expectedY, 1));
    }

    /// Each component goes from [-1, 1] to [0, 255]
    @Test
    void given_normals_when_exported_then_directionsAreColors()
    {
        // 1. Arrange
        final NormalMap map = mapOf(new Vector3Dd(0, 0, 5), new Vector3Dd(2, 0, 0),
            new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -3, 0));
        final String[] expected = {
            "<127, 127, 255>", "<255, 127, 127>", "<0, 127, 127>", "<127, 0, 127>"};

        // Action
        final RGBImageUncompressed image = map.exportToRgbImage();
        final RGBAImageUncompressed imageWithAlpha = map.exportToRgbaImage();

        // Assert
        for ( int i = 0; i < expected.length; i++ ) {
            assertThat(image.getPixel(i, 0)).hasToString(expected[i]);
            assertThat(imageWithAlpha.getPixelRgb(i, 0)).hasToString(expected[i]);
            assertThat(imageWithAlpha.getPixel(i, 0).getA() & 0xFF).isEqualTo(255);
        }
    }

    /// The level is 1 - cos(angle with the z axis)
    @Test
    void given_normals_when_gradientIsExported_then_levelGrowsWithTheInclination()
    {
        // 1. Arrange
        final NormalMap map = mapOf(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 3, 4),
            new Vector3Dd(Math.sqrt(3), 0, 1), new Vector3Dd(1, 0, 0));
        final double[] expected = {0, 0.2 * 255, 0.5 * 255, 255};

        // Action
        final RGBImageUncompressed image = map.exportToRgbImageGradient();
        final RGBAImageUncompressed imageWithAlpha = map.exportToRgbaImageGradient();

        // Assert
        for ( int i = 0; i < expected.length; i++ ) {
            final RGBPixel pixel = image.getPixel(i, 0);
            assertThat((double)(pixel.getR() & 0xFF)).isCloseTo(expected[i], within(1.0));
            assertThat(pixel.getG()).isEqualTo(pixel.getR());
            assertThat(pixel.getB()).isEqualTo(pixel.getR());
            assertThat(imageWithAlpha.getPixelRgb(i, 0)).hasToString(pixel.toString());
        }
    }

    @Test
    void given_map_when_movedToOtherAllocator_then_normalsAreKept()
    {
        // 1. Arrange
        final CountingArrayAllocator allocator = new CountingArrayAllocator();
        final NormalMap map = mapOf(new Vector3Dd(1, 2, 3), UNIT_SCALE);
        final NormalMap empty = new NormalMap();
        final Object initialAllocator = map.getArrayAllocator();

        // Action
        map.setArrayAllocator(allocator);
        empty.setArrayAllocator(allocator);

        // Assert
        assertThat(initialAllocator).isSameAs(HeapArrayAllocator.getInstance());
        assertThat(allocator.getAllocations()).isEqualTo(1);
        assertThat(allocator.getLastLength()).isEqualTo(6);
        assertThat(map.getNormal(0, 0)).isEqualTo(new Vector3Dd(1, 2, 3));
        assertThat(map.getSizeInBytes() - empty.getSizeInBytes()).isEqualTo(48);
    }

    @ParameterizedTest
    @CsvSource({"1, 1", "2, 2", "2, 5", "5, 2"})
    void given_imageWithoutInnerPixels_when_importBumpMap_then_mapIsFlat(int width, int height)
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();

        // Action
        final Vector3Dd used = map.importBumpMap(plane(width, height, 10, 10), UNIT_SCALE);

        // Assert
        assertThat(used).isEqualTo(UNIT_SCALE);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                expectVector(map.getNormal(x, y), new Vector3Dd(0, 0, 1));
            }
        }
    }

    @Test
    void given_tinyNegativePosition_when_getNormal_then_itIsTheFirstOne()
    {
        // 1. Arrange
        final NormalMap map = mapOf(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));

        // Action
        final Vector3Dd normal = map.getNormal(-1.0e-18, 0.0);

        // Assert
        expectVector(normal, new Vector3Dd(1, 0, 0));
    }

    /// Each component goes from [-1, 1] to [1, 255], and 0 is 128
    @Test
    void given_normals_when_exportedCentered_then_zeroIsTheMiddle()
    {
        // 1. Arrange
        final NormalMap map = mapOf(new Vector3Dd(0, 0, 5), new Vector3Dd(2, 0, 0),
            new Vector3Dd(-1, 0, 0), new Vector3Dd(0, -3, 0), new Vector3Dd(-1, 0, 1));
        final String[] expected = {
            "<128, 128, 255>", "<255, 128, 128>", "<1, 128, 128>", "<128, 1, 128>", "<38, 128, 217>"};

        // Action
        final RGBImageUncompressed image = map.exportToRgbImage(NormalMap.ColorEncoding.CENTERED);

        // Assert
        for ( int i = 0; i < 5; i++ ) {
            assertThat(image.getPixel(i, 0)).hasToString(expected[i]);
        }
    }

    /// The border that repeats
    @Test
    void given_repeatedHeights_when_importBumpMap_then_bordersLookAtTheOtherSide()
    {
        // 1. Arrange
        final double slope = 3.0;
        final double diagonal = Math.sqrt(1.0 + slope * slope);
        final Vector3Dd flat = new Vector3Dd(0, 0, 1);
        final Vector3Dd up = new Vector3Dd(-slope / diagonal, 0, 1 / diagonal);
        final Vector3Dd down = new Vector3Dd(slope / diagonal, 0, 1 / diagonal);
        final Vector3Dd upInY = new Vector3Dd(0, slope / diagonal, 1 / diagonal);
        final Vector3Dd downInY = new Vector3Dd(0, -slope / diagonal, 1 / diagonal);
        // A line of height 1 in the first column, or in the first row
        final Vector3Dd[] expectedOfColumn = {flat, down, flat, up};
        final Vector3Dd[] expectedOfRow = {flat, downInY, flat, upInY};
        final IndexedColorImageUncompressed column = new IndexedColorImageUncompressed();
        final IndexedColorImageUncompressed row = new IndexedColorImageUncompressed();
        column.init(4, 4);
        row.init(4, 4);
        for ( int i = 0; i < 4; i++ ) {
            column.putPixel(0, i, 255);
            row.putPixel(i, 0, 255);
        }
        final NormalMap mapOfColumn = new NormalMap();
        final NormalMap mapOfRow = new NormalMap();

        // Action
        mapOfColumn.importBumpMap(column, new Vector3Dd(2 * slope, 2 * slope, 1), true);
        mapOfRow.importBumpMap(row, new Vector3Dd(2 * slope, 2 * slope, 1), true);

        // Assert
        for ( int y = 0; y < 4; y++ ) {
            for ( int x = 0; x < 4; x++ ) {
                expectVector(mapOfColumn.getNormal(x, y), expectedOfColumn[x]);
                expectVector(mapOfRow.getNormal(x, y), expectedOfRow[y]);
            }
        }
    }

    @Test
    void given_repeatedImageOfOnePixel_when_importBumpMap_then_mapIsFlat()
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();

        // Action
        map.importBumpMap(plane(1, 1, 0, 0), UNIT_SCALE, true);

        // Assert
        expectVector(map.getNormal(0, 0), new Vector3Dd(0, 0, 1));
    }
}
