package vsdk.toolkit.media.image;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class MipmapSizesTest
{
    @Test
    void given_sides_when_levelsAreCounted_then_theyEndInOnePixel()
    {
        assertThat(MipmapSizes.computeLevelCount(1, 1)).isEqualTo(1);
        assertThat(MipmapSizes.computeLevelCount(256, 4)).isEqualTo(9);
        assertThat(MipmapSizes.computeLevelCount(3, 300)).isEqualTo(9);
        assertThat(MipmapSizes.computeSide(300, 2)).isEqualTo(75);
        assertThat(MipmapSizes.computeSide(3, 5)).isEqualTo(1);
        assertThat(MipmapSizes.isPowerOfTwo(64)).isTrue();
        assertThat(MipmapSizes.isPowerOfTwo(96)).isFalse();
        assertThat(MipmapSizes.isPowerOfTwo(0)).isFalse();
    }
}
