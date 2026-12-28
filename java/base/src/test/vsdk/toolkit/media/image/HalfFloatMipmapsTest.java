package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class HalfFloatMipmapsTest
{
    @Test
    void given_allTheNumbers_when_decodedAndEncoded_then_theyAreTheSame()
    {
        for ( int i = 0; i < 0x10000; i++ ) {
            // The ones from 0x7c00 on are not finite numbers
            if ( (i & 0x7fff) < 0x7c00 ) {
                assertThat((int)HalfFloatMipmaps.encode(HalfFloatMipmaps.decode((char)i))).isEqualTo(i);
            }
        }
        assertThat(HalfFloatMipmaps.decode(HalfFloatMipmaps.ONE)).isEqualTo(1.0f);
        assertThat(HalfFloatMipmaps.decode((char)0xc000)).isEqualTo(-2.0f);
        assertThat((int)HalfFloatMipmaps.encode(65504.0f)).isEqualTo(0x7bff);
        assertThat((int)HalfFloatMipmaps.encode(1.0e6f)).isEqualTo(0x7c00);
    }

    @Test
    void given_twoRowsOfValues_when_halved_then_thePixelIsTheirMean()
    {
        // 1. Arrange
        final RGBAImageHDRUncompressed image = new RGBAImageHDRUncompressed();
        image.allocate(3, 2);
        for ( int i = 0; i < 24; i++ ) {
            image.getRawImageDirectBuffer()[i] = HalfFloatMipmaps.encode(i < 12 ? 1.0f : 2.0f);
        }

        // Action
        final RGBAImageHDRUncompressed half = HalfFloatMipmaps.createHalf(image);

        // Assert
        assertThat(half.getXSize()).isEqualTo(1);
        assertThat(half.getYSize()).isEqualTo(1);
        for ( int i = 0; i < RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL; i++ ) {
            assertThat(HalfFloatMipmaps.decode(half.getRawImageDirectBuffer()[i])).isEqualTo(1.5f);
        }
    }
}
