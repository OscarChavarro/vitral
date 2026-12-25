package vsdk.toolkit.render;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

/**
Creates the images used by the renderers that draw text labels as textures
(viewport titles, axis names, the labels of the gizmos in the OpenGL and
WebGL adapters). It isolates the rendering classes from the technology used
to rasterize text (AWT fonts, FreeType, X11 fonts, a canvas...), which is
provided by the caller (see `LabelImageCache`).
*/
public interface LabelImageProvider
{
    /** Font size, in pixels, of the labels created without giving one. */
    int DEFAULT_FONT_SIZE = 14;

    /**
    @param text the text to draw
    @param color the color of the text
    @param fontSize the size of the font, in pixels
    @return an image with the text on transparent background
    */
    /// OWN (return): new image, or null; the caller holds it.
    RGBAImageUncompressed createLabelImage(String text, ColorRgb color,
                                           int fontSize);

    /**
    @param text the text to draw
    @param color the color of the text
    @return an image with the text with the default font size
    */
    /// OWN (return): new image, or null; the caller holds it.
    default RGBAImageUncompressed createLabelImage(String text, ColorRgb color)
    {
        return createLabelImage(text, color, DEFAULT_FONT_SIZE);
    }
}
