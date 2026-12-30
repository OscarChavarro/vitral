package vsdk.toolkit.render.jogl.gizmo;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.render.LabelImageCache;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.Jogl4ColoredPrimitiveRenderer;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl4LineRenderer;

/**
Draws a `Gizmo2DDrawList` over a viewport with the GL4 core pipeline: the
OpenGL backend of the 2D presentations of the gizmos (`InputGizmo2DPainter`,
the labels of `TranslateGizmo2DPainter` and `RotateGizmo2DPainter`...), as
`AwtGizmo2DDrawListRenderer` is the AWT one.

Polygons (which must be convex) are drawn as triangle fans, lines with
`Jogl4LineRenderer` and labels as textured quads with the images of a
`LabelImageCache`, all over the whole surface of the viewport set and
clipped to the area of the viewport with the scissor test. The state changed
is restored.

There must be one renderer for each list drawn in a frame, as the images of
the labels not drawn in a call are released at its end.
*/
public class Jogl4Gizmo2DDrawListRenderer
{
    private static final float[] QUAD_UVS = {
        0, 0,  1, 0,  1, 1,
        0, 0,  1, 1,  0, 1
    };

    private final LabelImageCache labelImageCache;

    /**
    @param provider rasterizer of the texts of the labels
    */
    public Jogl4Gizmo2DDrawListRenderer(LabelImageProvider provider)
    {
        labelImageCache = new LabelImageCache(provider);
    }

    /**
    @return the measurer of the texts as this renderer draws them, for the
    painters that lay out labels
    */
    public LabelImageCache getLabelImageCache()
    {
        return labelImageCache;
    }

    /**
    @param gl OpenGL context
    @param list primitives, in pixels of the viewport from its upper left
    corner
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param surfaceWidth width of the surface, in pixels (0 to take it from
    the current OpenGL viewport)
    @param surfaceHeight height of the surface, in pixels
    */
    public void draw(GL4 gl, Gizmo2DDrawList list, int viewportStartX,
                     int viewportStartY, int viewportWidth, int viewportHeight,
                     int surfaceWidth, int surfaceHeight)
    {
        if ( gl == null || list == null ) {
            return;
        }
        int[] currentViewport = new int[4];
        int[] previousScissor = new int[4];

        gl.glGetIntegerv(GL4.GL_VIEWPORT, currentViewport, 0);
        if ( surfaceWidth <= 0 || surfaceHeight <= 0 ) {
            surfaceWidth = currentViewport[0] + currentViewport[2];
            surfaceHeight = currentViewport[1] + currentViewport[3];
        }
        boolean scissorWasEnabled = gl.glIsEnabled(GL4.GL_SCISSOR_TEST);
        gl.glGetIntegerv(GL4.GL_SCISSOR_BOX, previousScissor, 0);

        gl.glViewport(0, 0, surfaceWidth, surfaceHeight);
        gl.glEnable(GL4.GL_SCISSOR_TEST);
        gl.glScissor(viewportStartX, viewportStartY, viewportWidth, viewportHeight);
        gl.glDisable(GL4.GL_DEPTH_TEST);
        gl.glDisable(GL4.GL_CULL_FACE);
        gl.glPolygonMode(GL4.GL_FRONT_AND_BACK, GL4.GL_FILL);
        gl.glEnable(GL4.GL_BLEND);
        gl.glBlendFunc(GL4.GL_SRC_ALPHA, GL4.GL_ONE_MINUS_SRC_ALPHA);

        // Pixels of the viewport (from its upper left corner) to clip space
        Matrix4x4d toClip = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 2.0 / surfaceWidth)
            .withVal(0, 3, 2.0 * viewportStartX / surfaceWidth - 1.0)
            .withVal(1, 1, -2.0 / surfaceHeight)
            .withVal(1, 3, 2.0 * (viewportStartY + viewportHeight) / surfaceHeight - 1.0);

        for ( Gizmo2DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            switch ( p.getKind() ) {
              case POLYGON -> drawPolygon(gl, toClip, p);
              case LINE -> drawLine(gl, toClip, p);
              case LABEL -> drawLabel(gl, toClip, p);
            }
        }

        gl.glDisable(GL4.GL_BLEND);
        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glScissor(previousScissor[0], previousScissor[1], previousScissor[2],
            previousScissor[3]);
        if ( !scissorWasEnabled ) {
            gl.glDisable(GL4.GL_SCISSOR_TEST);
        }
        gl.glViewport(currentViewport[0], currentViewport[1], currentViewport[2],
            currentViewport[3]);
        for ( RGBAImageUncompressed image : labelImageCache.releaseUnused() ) {
            Jogl4ImageRenderer.unload(gl, image);
        }
    }

    private static void drawPolygon(GL4 gl, Matrix4x4d toClip,
                                    Gizmo2DDrawList.Primitive p)
    {
        int n = p.getNumberOfVertices();
        float[] positions = new float[n * 3];
        float[] colors = new float[n * 4];
        ColorRgb c = p.getColor();

        for ( int i = 0; i < n; i++ ) {
            positions[3*i] = (float)p.getX(i);
            positions[3*i + 1] = (float)p.getY(i);
            colors[4*i] = (float)c.r();
            colors[4*i + 1] = (float)c.g();
            colors[4*i + 2] = (float)c.b();
            colors[4*i + 3] = (float)p.getOpacity();
        }
        Jogl4ColoredPrimitiveRenderer.draw(gl, toClip, GL4.GL_TRIANGLE_FAN,
            positions, colors);
    }

    private static void drawLine(GL4 gl, Matrix4x4d toClip,
                                 Gizmo2DDrawList.Primitive p)
    {
        ColorRgb c = p.getColor();
        float[] positions = {
            (float)p.getX(0), (float)p.getY(0), 0,
            (float)p.getX(1), (float)p.getY(1), 0
        };
        float[] colors = {
            (float)c.r(), (float)c.g(), (float)c.b(),
            (float)c.r(), (float)c.g(), (float)c.b()
        };
        Jogl4LineRenderer.drawLines(gl, toClip, positions, colors,
            (float)p.getWidth());
    }

    private void drawLabel(GL4 gl, Matrix4x4d toClip, Gizmo2DDrawList.Primitive p)
    {
        RGBAImageUncompressed image = labelImageCache.get(p.getText(), p.getColor(),
            p.getFontSize());
        double width = image.getXSize();
        double height = image.getYSize();
        double x0 = p.getX(0);
        double y1 = p.getY(0);

        if ( p.getAlignment() == Gizmo2DDrawList.Alignment.CENTER ) {
            x0 -= width / 2;
            y1 += height / 2;
        }
        x0 = Math.round(x0);
        y1 = Math.round(y1);
        double x1 = x0 + width;
        double y0 = y1 - height;
        // The rows of the image go up: its first row is the lower one
        float[] positions = {
            (float)x0, (float)y1, 0,
            (float)x1, (float)y1, 0,
            (float)x1, (float)y0, 0,
            (float)x0, (float)y1, 0,
            (float)x1, (float)y0, 0,
            (float)x0, (float)y0, 0
        };
        int texture = Jogl4ImageRenderer.activate(gl, image);

        Jogl4ImageRenderer.drawTexturedQuad(gl, texture, toClip, positions,
            QUAD_UVS, 1.0f, 1.0f, 1.0f);
    }

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL4 gl)
    {
        for ( RGBAImageUncompressed image : labelImageCache.releaseAll() ) {
            Jogl4ImageRenderer.unload(gl, image);
        }
    }

    /**
    Forgets the textures of the labels, because the context that owned them
    is gone; they are created again when needed.
    */
    public void invalidateGlResources()
    {
        labelImageCache.releaseAll();
    }
}
