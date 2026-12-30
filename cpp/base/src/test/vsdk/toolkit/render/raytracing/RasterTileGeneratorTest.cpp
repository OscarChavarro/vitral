#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"

/*
C++ counterpart of Java's `RasterTileGeneratorTest`.
*/

TEST(RasterTileGeneratorTest, given_serialStrategy_when_generatingTiles_then_returnsSingleFullImageTile)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(10, 6);

    RasterTileGenerator generator(RasterTileGenerationStrategy::SERIAL, &image, 10, 6, 4);

    // Action
    const java::ArrayList<RasterTileArea>& tiles = generator.getTiles();

    // Assert
    ASSERT_EQ(1, tiles.size());
    const RasterTileArea tile = tiles.get(0);
    EXPECT_EQ(&image, tile.getImage());
    EXPECT_EQ(0, tile.getStartX());
    EXPECT_EQ(0, tile.getStartY());
    EXPECT_EQ(10, tile.getWidth());
    EXPECT_EQ(6, tile.getHeight());
    EXPECT_EQ(10, tile.getEndX());
    EXPECT_EQ(6, tile.getEndY());
}

TEST(RasterTileGeneratorTest, given_linearStrategy_when_generatingTiles_then_splitsInHorizontalBands)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(8, 7);

    RasterTileGenerator generator(RasterTileGenerationStrategy::LINEAR, &image, 8, 7, 3);

    // Action
    const java::ArrayList<RasterTileArea>& tiles = generator.getTiles();

    // Assert
    ASSERT_EQ(3, tiles.size());
    EXPECT_EQ(&image, tiles.get(0).getImage());
    EXPECT_EQ(0, tiles.get(0).getStartX());
    EXPECT_EQ(0, tiles.get(0).getStartY());
    EXPECT_EQ(8, tiles.get(0).getWidth());
    EXPECT_EQ(3, tiles.get(0).getHeight());
    EXPECT_EQ(8, tiles.get(0).getEndX());
    EXPECT_EQ(3, tiles.get(0).getEndY());

    EXPECT_EQ(3, tiles.get(1).getStartY());
    EXPECT_EQ(2, tiles.get(1).getHeight());
    EXPECT_EQ(5, tiles.get(1).getEndY());
    EXPECT_EQ(5, tiles.get(2).getStartY());
    EXPECT_EQ(2, tiles.get(2).getHeight());
    EXPECT_EQ(7, tiles.get(2).getEndY());
}

TEST(RasterTileGeneratorTest, given_regionOrigin_when_generatingTiles_then_preservesTileAbsolutePosition)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(20, 20);

    RasterTileGenerator generator(RasterTileGenerationStrategy::SERIAL, &image, 4, 6, 9, 5, 1);

    // Action
    const RasterTileArea tile = generator.getTiles().get(0);

    // Assert
    EXPECT_EQ(&image, tile.getImage());
    EXPECT_EQ(4, tile.getStartX());
    EXPECT_EQ(6, tile.getStartY());
    EXPECT_EQ(9, tile.getWidth());
    EXPECT_EQ(5, tile.getHeight());
    EXPECT_EQ(13, tile.getEndX());
    EXPECT_EQ(11, tile.getEndY());
}

TEST(RasterTileGeneratorTest, given_moreThreadsThanRows_when_generatingTiles_then_eachRowIsATile)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(8, 7);

    // Action
    RasterTileGenerator generator(RasterTileGenerationStrategy::LINEAR, &image, 2, 3, 5, 4, 9);

    // Assert
    const java::ArrayList<RasterTileArea>& tiles = generator.getTiles();
    ASSERT_EQ(4, tiles.size());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(2, tiles.get(i).getStartX());
        EXPECT_EQ(3 + i, tiles.get(i).getStartY());
        EXPECT_EQ(5, tiles.get(i).getWidth());
        EXPECT_EQ(1, tiles.get(i).getHeight());
    }
}

TEST(RasterTileGeneratorTest, given_invalidRegions_when_created_then_theyAreRejected)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(8, 7);
    const RasterTileGenerationStrategy linear = RasterTileGenerationStrategy::LINEAR;

    // Action / Assert
    EXPECT_THROW(RasterTileGenerator(linear, nullptr, 8, 7, 1), java::IllegalArgumentException);
    EXPECT_THROW(RasterTileGenerator(linear, &image, -1, 0, 4, 4, 1), java::IllegalArgumentException);
    EXPECT_THROW(RasterTileGenerator(linear, &image, 0, 0, 0, 4, 1), java::IllegalArgumentException);
    EXPECT_THROW(RasterTileGenerator(linear, &image, 5, 0, 4, 4, 1), java::IllegalArgumentException);
    EXPECT_THROW(RasterTileGenerator(linear, &image, 0, 5, 4, 3, 1), java::IllegalArgumentException);
    EXPECT_THROW(RasterTileGenerator(linear, &image, 8, 7, 0), java::IllegalArgumentException);
}
