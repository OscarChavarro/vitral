package vsdk.toolkit.render;

import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the technology independent steps of the label image providers.
*/
class LabelImageComposerTest
{
    @Test
    void given_multibyteText_when_decoded_then_codePoints()
    {
        // 1. Arrange
        byte[] text = "añ€😀".getBytes(StandardCharsets.UTF_8);

        // Action
        long[] codePoints = LabelImageComposer.decodeUtf8(text);

        // Assert
        assertThat(codePoints).containsExactly(0x61, 0xF1, 0x20AC, 0x1F600);
    }

    @Test
    void given_textWithZeroByte_when_decoded_then_endsThere()
    {
        // 1. Arrange
        byte[] text = { 'a', 'b', 0, 'c' };

        // Action
        long[] codePoints = LabelImageComposer.decodeUtf8(text);

        // Assert
        assertThat(codePoints).containsExactly('a', 'b');
    }

    @Test
    void given_metrics_when_sizeComputed_then_marginsAddedAndAtLeastOne()
    {
        // 1. Arrange
        int textWidth = 30;

        // Action
        int width = LabelImageComposer.calculateLabelWidth(textWidth);
        int height = LabelImageComposer.calculateLabelHeight(11, 3);

        // Assert
        assertThat(width).isEqualTo(34);
        assertThat(height).isEqualTo(18);
        assertThat(LabelImageComposer.calculateLabelWidth(-10)).isEqualTo(1);
    }

    @Test
    void given_overlappingGlyphs_when_added_then_maximumCoverageClipped()
    {
        // 1. Arrange
        int[] coverage = new int[3 * 2];
        int[] glyph = { 100, 200, 50, 10 };

        // Action
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 0, 0);
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, 1, 1);
        LabelImageComposer.addGlyphCoverage(coverage, 3, 2, glyph, 2, 2, 2, -1, -1);

        // Assert
        // The second pass covers (1, 1) and (2, 1); the third only (0, 0)
        assertThat(coverage).containsExactly(100, 200, 0, 50, 100, 200);
    }

    @Test
    void given_coverage_when_composed_then_colorWithCoverageAlphaBottomRowFirst()
    {
        // 1. Arrange
        int[] coverage = { 255, 0, 128, 64 };
        ColorRgb color = new ColorRgb(1.0, 0.5, 0.0);

        // Action
        RGBAImageUncompressed image =
            LabelImageComposer.composeCoverageImage(coverage, 2, 2, color);

        // Assert
        byte[] rgba = image.getRawImage();
        assertThat(image.getXSize()).isEqualTo(2);
        assertThat(rgba[0] & 0xFF).isEqualTo(255);
        assertThat(rgba[1] & 0xFF).isEqualTo(127);
        assertThat(rgba[2] & 0xFF).isEqualTo(0);
        // The first image row is the last coverage row
        assertThat(rgba[3] & 0xFF).isEqualTo(128);
        assertThat(rgba[7] & 0xFF).isEqualTo(64);
        assertThat(rgba[11] & 0xFF).isEqualTo(255);
        assertThat(rgba[15] & 0xFF).isEqualTo(0);
    }
}
