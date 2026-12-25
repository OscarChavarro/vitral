import type { ColorRgb } from "../common/color/ColorRgb.js";
import type { RGBAImageUncompressed } from "../media/image/RGBAImageUncompressed.js";

/**
Port of `vsdk.toolkit.render.LabelImageProvider`.

Creates the images used by the renderers that draw text labels as textures
(viewport titles, axis names, the labels of the gizmos in the OpenGL and
WebGL adapters). It isolates the rendering classes from the technology used
to rasterize text (AWT fonts, FreeType, X11 fonts, a canvas...), which is
provided by the caller (see `LabelImageCache`).

Java's `default` method (a label with the default font size) has no
counterpart in a TypeScript interface: callers pass
`LABEL_IMAGE_DEFAULT_FONT_SIZE`.
*/
export interface LabelImageProvider {
    /**
    @param text the text to draw
    @param color the color of the text
    @param fontSize the size of the font, in pixels
    @return an image with the text on transparent background
    */
    /// OWN (return): new image, or null; the caller owns it
    createLabelImage(text: string, color: ColorRgb, fontSize: number): RGBAImageUncompressed;
}

/** Font size, in pixels, of the labels created without giving one. */
export const LABEL_IMAGE_DEFAULT_FONT_SIZE: number = 14;
