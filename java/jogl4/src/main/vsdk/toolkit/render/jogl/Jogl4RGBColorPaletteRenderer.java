package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.RGBColorPalettePainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
Draws an `RGBColorPalette` over a viewport, as a HUD: the bar of
`RGBColorPalettePainter` (one band per color, a white frame, the name of the
palette and, for a selected color, two white triangles that point to it
and its code `#RRGGBB`),
drawn by `Jogl4Gizmo2DDrawListRenderer` with the GL4 core pipeline. It is
the OpenGL presentation of a palette, as `AwtRGBColorPaletteRenderer` is the
AWT one. The state of OpenGL it changes is restored.
*/
public class Jogl4RGBColorPaletteRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer listRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the name of the palette and of the code of the color
    */
    public Jogl4RGBColorPaletteRenderer(LabelImageProvider provider)
    {
        listRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    @param gl OpenGL context
    @param palette the palette to draw
    @param name the name written over the bar, such as `"palette[0]"`
    @param selectedColor the index of the color the triangles point to, or
    -1 for none
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, RGBColorPalette palette, String name,
                     int selectedColor, int viewportStartX, int viewportStartY,
                     int viewportWidth, int viewportHeight)
    {
        list.clear();
        RGBColorPalettePainter.paint(list, palette, name, selectedColor,
            viewportWidth, viewportHeight, listRenderer.getLabelImageCache());
        listRenderer.draw(gl, list, viewportStartX, viewportStartY,
            viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Deletes the texture of the name.
    PRE: the OpenGL context that created it is current.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        listRenderer.disposeGlResources(gl);
    }
}
