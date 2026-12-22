package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the cache of the label images drawn as textures.
*/
class LabelImageCacheTest
{
    /**
    Rasterizes each character as a block of 7 x (font size) pixels, and
    keeps the texts it was asked for.
    */
    private static class FakeProvider implements LabelImageProvider
    {
        final List<String> texts = new ArrayList<String>();

        @Override
        public RGBAImageUncompressed createLabelImage(String text, ColorRgb color,
                                                      int fontSize)
        {
            RGBAImageUncompressed image = new RGBAImageUncompressed();

            texts.add(text);
            image.init(7 * text.length(), fontSize);
            return image;
        }
    }

    @Test
    void given_labelAskedTwice_when_got_then_isRasterizedOnce()
    {
        // 1. Arrange
        FakeProvider provider = new FakeProvider();
        LabelImageCache cache = new LabelImageCache(provider);
        ColorRgb red = new ColorRgb(1, 0, 0);

        // Action
        RGBAImageUncompressed first = cache.get("X", red, 14);
        RGBAImageUncompressed second = cache.get("X", red, 14);
        cache.releaseUnused();
        RGBAImageUncompressed third = cache.get("X", red, 14);

        // Assert
        assertThat(second).isSameAs(first);
        assertThat(third).isSameAs(first);
        assertThat(provider.texts).containsExactly("X");
    }

    @Test
    void given_otherColorOrSize_when_got_then_isAnotherImage()
    {
        // 1. Arrange
        LabelImageCache cache = new LabelImageCache(new FakeProvider());

        // Action
        RGBAImageUncompressed a = cache.get("X", new ColorRgb(1, 0, 0), 14);
        RGBAImageUncompressed b = cache.get("X", new ColorRgb(0, 1, 0), 14);
        RGBAImageUncompressed c = cache.get("X", new ColorRgb(1, 0, 0), 20);

        // Assert
        assertThat(b).isNotSameAs(a);
        assertThat(c).isNotSameAs(a);
        assertThat(c.getYSize()).isEqualTo(20);
    }

    @Test
    void given_labelNotDrawnInAFrame_when_released_then_isReturnedOnce()
    {
        // 1. Arrange
        LabelImageCache cache = new LabelImageCache(new FakeProvider());
        ColorRgb white = new ColorRgb(1, 1, 1);
        RGBAImageUncompressed kept = cache.get("kept", white, 14);
        RGBAImageUncompressed dropped = cache.get("dropped", white, 14);
        cache.releaseUnused();

        // Action
        cache.get("kept", white, 14);
        ArrayList<RGBAImageUncompressed> unused = cache.releaseUnused();
        ArrayList<RGBAImageUncompressed> unusedAgain = cache.releaseUnused();
        ArrayList<RGBAImageUncompressed> all = cache.releaseAll();

        // Assert
        assertThat(unused).containsExactly(dropped);
        assertThat(unusedAgain).containsExactly(kept);
        assertThat(all).isEmpty();
    }

    @Test
    void given_texts_when_measured_then_sizesComeFromTheirImages()
    {
        // 1. Arrange
        FakeProvider provider = new FakeProvider();
        LabelImageCache cache = new LabelImageCache(provider);

        // Action
        int width = cache.getTextWidth("12.5", 14);
        int widthAgain = cache.getTextWidth("12.5", 14);
        int height = cache.getTextHeight(16);

        // Assert
        assertThat(width).isEqualTo(28);
        assertThat(widthAgain).isEqualTo(28);
        assertThat(height).isEqualTo(16);
        assertThat(provider.texts).containsExactly("12.5", "0");
    }

    @Test
    void given_emptyText_when_got_then_aBlankImageIsRasterized()
    {
        // 1. Arrange
        FakeProvider provider = new FakeProvider();
        LabelImageCache cache = new LabelImageCache(provider);

        // Action
        RGBAImageUncompressed image = cache.get("", new ColorRgb(1, 1, 1), 14);

        // Assert
        assertThat(image.getXSize()).isEqualTo(7);
        assertThat(provider.texts).containsExactly(" ");
    }
}
