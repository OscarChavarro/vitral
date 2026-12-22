package vsdk.toolkit.gui;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

/**
The visual characteristics of text: font, colors, border and the images of
the characters already drawn.
*/
class TextVisualConfigurationTest
{
    @Test
    void given_newConfiguration_when_created_then_isWhiteOnBlackWithoutFont()
    {
        // Action
        TextVisualConfiguration configuration = new TextVisualConfiguration();

        // Assert
        assertThat(configuration.getFontName()).isNull();
        assertThat(configuration.getFontSize()).isEqualTo(16);
        assertThat(configuration.getBorderSize()).isEqualTo(1);
        assertThat(configuration.getForegroundColor().getR()).isEqualTo(1.0);
        assertThat(configuration.getForegroundColor().getG()).isEqualTo(1.0);
        assertThat(configuration.getForegroundColor().getB()).isEqualTo(1.0);
        assertThat(configuration.getBackgroundColor().getR()).isEqualTo(0.0);
        assertThat(configuration.getBackgroundColor().getG()).isEqualTo(0.0);
        assertThat(configuration.getBackgroundColor().getB()).isEqualTo(0.0);
        assertThat(configuration.getCharacterSprites()).isEmpty();
    }

    @Test
    void given_changedConfiguration_when_readingIt_then_givesTheNewValues()
    {
        // 1. Arrange
        TextVisualConfiguration configuration = new TextVisualConfiguration();
        ColorRgb red = new ColorRgb(1, 0, 0);
        ColorRgb blue = new ColorRgb(0, 0, 1);
        RGBAImageUncompressed sprite = new RGBAImageUncompressed();

        // Action
        configuration.setFontName("Courier");
        configuration.setFontSize(24);
        configuration.setBorderSize(3);
        configuration.setForegroundColor(red);
        configuration.setBackgroundColor(blue);
        configuration.getCharacterSprites().put("A", sprite);

        // Assert
        assertThat(configuration.getFontName()).isEqualTo("Courier");
        assertThat(configuration.getFontSize()).isEqualTo(24);
        assertThat(configuration.getBorderSize()).isEqualTo(3);
        assertThat(configuration.getForegroundColor()).isSameAs(red);
        assertThat(configuration.getBackgroundColor()).isSameAs(blue);
        assertThat(configuration.getCharacterSprites().get("A")).isSameAs(sprite);
        assertThat(configuration.getCharacterSprites()).hasSize(1);
    }
}
