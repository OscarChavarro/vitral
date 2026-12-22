package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL4;

// VSDK classes
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomColorMap;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.doom.DoomColorMapPainter;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo2DDrawListRenderer;

/**
Draws a `DoomColorMap` over a viewport, as a HUD: the bars of
`DoomColorMapPainter` (a palette A, the palette B that the map gives it, and
"A", a hollow arrow and "B" over them), drawn by
`Jogl4Gizmo2DDrawListRenderer` with the GL4 core pipeline. The state of
OpenGL it changes is restored.
*/
public class Jogl4DoomColorMapRenderer
{
    private final Jogl4Gizmo2DDrawListRenderer listRenderer;
    private final Gizmo2DDrawList list;

    /**
    @param provider rasterizer of the letters A and B
    */
    public Jogl4DoomColorMapRenderer(LabelImageProvider provider)
    {
        listRenderer = new Jogl4Gizmo2DDrawListRenderer(provider);
        list = new Gizmo2DDrawList();
    }

    /**
    @param gl OpenGL context
    @param original the palette A (one of PLAYPAL)
    @param map the light map applied to it
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    public void draw(GL4 gl, RGBColorPalette original, DoomColorMap map,
                     int viewportStartX, int viewportStartY,
                     int viewportWidth, int viewportHeight)
    {
        list.clear();
        DoomColorMapPainter.paint(list, original, map, viewportWidth,
            viewportHeight);
        listRenderer.draw(gl, list, viewportStartX, viewportStartY,
            viewportWidth, viewportHeight, 0, 0);
    }

    /**
    Deletes the textures of the letters.
    PRE: the OpenGL context that created them is current.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        listRenderer.disposeGlResources(gl);
    }
}
