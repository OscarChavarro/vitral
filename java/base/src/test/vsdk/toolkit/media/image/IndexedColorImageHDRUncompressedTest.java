package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class IndexedColorImageHDRUncompressedTest
{
    @Test
    void given_allocatedImage_when_indicesAreStored_then_theyAreUnsignedBytes()
    {
        // 1. Arrange
        final IndexedColorImageHDRUncompressed image = new IndexedColorImageHDRUncompressed();
        image.allocate(3, 2);

        // Action
        image.setPixel(2, 0, 255);
        image.setPixel(0, 1, 128);

        // Assert
        assertThat(image.getXSize()).isEqualTo(3);
        assertThat(image.getYSize()).isEqualTo(2);
        assertThat(image.getPixel(2, 0)).isEqualTo(255);
        assertThat(image.getPixel(0, 1)).isEqualTo(128);
        assertThat(image.getPixel(1, 1)).isZero();
    }

    @Test
    void given_colorMap_when_set_then_itIsIndependentOfThePixels()
    {
        // 1. Arrange
        final IndexedColorImageHDRUncompressed image = new IndexedColorImageHDRUncompressed();
        final RGBAPixelHDR[] colors = {new RGBAPixelHDR(), new RGBAPixelHDR()};

        // Action
        image.setXSize(5);
        image.setYSize(4);
        image.setColorTable(colors);
        image.setColorMapSize(2);

        // Assert
        assertThat(image.getXSize() * image.getYSize()).isEqualTo(20);
        assertThat(image.getColorTable()).isSameAs(colors);
        assertThat(image.getColorMapSize()).isEqualTo(2);
    }
}
