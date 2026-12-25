package vsdk.toolkit.render.raytracing;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.image.RGBImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class RasterTileGeneratorTest
{
    @Test
    void given_serialStrategy_when_generatingTiles_then_returnsSingleFullImageTile()
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(10, 6);

        RasterTileGenerator generator = new RasterTileGenerator(
            RasterTileGenerationStrategy.SERIAL, image, 10, 6, 4);

        // Action
        List<RasterTileArea> tiles = generator.getTiles();

        // Assert
        assertThat(tiles).hasSize(1);
        RasterTileArea tile = tiles.get(0);
        assertThat(tile.getImage()).isSameAs(image);
        assertThat(tile.getStartX()).isEqualTo(0);
        assertThat(tile.getStartY()).isEqualTo(0);
        assertThat(tile.getWidth()).isEqualTo(10);
        assertThat(tile.getHeight()).isEqualTo(6);
        assertThat(tile.getEndX()).isEqualTo(10);
        assertThat(tile.getEndY()).isEqualTo(6);
    }

    @Test
    void given_linearStrategy_when_generatingTiles_then_splitsInHorizontalBands()
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(8, 7);

        RasterTileGenerator generator = new RasterTileGenerator(
            RasterTileGenerationStrategy.LINEAR, image, 8, 7, 3);

        // Action
        List<RasterTileArea> tiles = generator.getTiles();

        // Assert
        assertThat(tiles).hasSize(3);
        assertThat(tiles.get(0).getImage()).isSameAs(image);
        assertThat(tiles.get(0).getStartX()).isEqualTo(0);
        assertThat(tiles.get(0).getStartY()).isEqualTo(0);
        assertThat(tiles.get(0).getWidth()).isEqualTo(8);
        assertThat(tiles.get(0).getHeight()).isEqualTo(3);
        assertThat(tiles.get(0).getEndX()).isEqualTo(8);
        assertThat(tiles.get(0).getEndY()).isEqualTo(3);

        assertThat(tiles.get(1).getStartY()).isEqualTo(3);
        assertThat(tiles.get(1).getHeight()).isEqualTo(2);
        assertThat(tiles.get(1).getEndY()).isEqualTo(5);
        assertThat(tiles.get(2).getStartY()).isEqualTo(5);
        assertThat(tiles.get(2).getHeight()).isEqualTo(2);
        assertThat(tiles.get(2).getEndY()).isEqualTo(7);
    }

    @Test
    void given_regionOrigin_when_generatingTiles_then_preservesTileAbsolutePosition()
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(20, 20);

        RasterTileGenerator generator = new RasterTileGenerator(
            RasterTileGenerationStrategy.SERIAL, image, 4, 6, 9, 5, 1);

        // Action
        RasterTileArea tile = generator.getTiles().get(0);

        // Assert
        assertThat(tile.getImage()).isSameAs(image);
        assertThat(tile.getStartX()).isEqualTo(4);
        assertThat(tile.getStartY()).isEqualTo(6);
        assertThat(tile.getWidth()).isEqualTo(9);
        assertThat(tile.getHeight()).isEqualTo(5);
        assertThat(tile.getEndX()).isEqualTo(13);
        assertThat(tile.getEndY()).isEqualTo(11);
    }

    @Test
    void given_moreThreadsThanRows_when_generatingTiles_then_eachRowIsATile()
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(8, 7);

        // Action
        RasterTileGenerator generator = new RasterTileGenerator(
            RasterTileGenerationStrategy.LINEAR, image, 2, 3, 5, 4, 9);

        // Assert
        List<RasterTileArea> tiles = generator.getTiles();
        assertThat(tiles).hasSize(4);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(tiles.get(i).getStartX()).isEqualTo(2);
            assertThat(tiles.get(i).getStartY()).isEqualTo(3 + i);
            assertThat(tiles.get(i).getWidth()).isEqualTo(5);
            assertThat(tiles.get(i).getHeight()).isEqualTo(1);
        }
    }

    @Test
    void given_invalidRegions_when_created_then_theyAreRejected()
    {
        // 1. Arrange
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(8, 7);

        // Action / Assert
        assertRejected(null, 0, 0, 8, 7, 1);
        assertRejected(image, -1, 0, 4, 4, 1);
        assertRejected(image, 0, 0, 0, 4, 1);
        assertRejected(image, 5, 0, 4, 4, 1);
        assertRejected(image, 0, 5, 4, 3, 1);
        assertRejected(image, 0, 0, 8, 7, 0);
    }

    private static void assertRejected(RGBImageUncompressed image, int x, int y, int width, int height, int threads)
    {
        assertThatThrownBy(() -> new RasterTileGenerator(
            RasterTileGenerationStrategy.LINEAR, image, x, y, width, height, threads))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
