package vsdk.toolkit.render.jogl.gizmo;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.render.LabelImageCache;
import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.jogl.Jogl2ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

/**
Draws a `Gizmo2DDrawList` over a viewport in OpenGL immediate mode: the fixed
pipeline counterpart of `Jogl4Gizmo2DDrawListRenderer`, as the
`OpenGL1Gizmo2DDrawListRenderer` of C++ is.

Polygons (which must be convex) are drawn as triangle fans, lines with the
wide lines of OpenGL and labels as textured quads with the images of a
`LabelImageCache`, all over the whole surface of the viewport set and
clipped to the area of the viewport with the scissor test. The state changed
is restored.

There must be one renderer for each list drawn in a frame, as the images of
the labels not drawn in a call are released at its end.
*/
public class Jogl2Gizmo2DDrawListRenderer extends Jogl2Renderer
{
    private final LabelImageCache labelImageCache;

    /**
    @param provider rasterizer of the texts of the labels
    */
    public Jogl2Gizmo2DDrawListRenderer(LabelImageProvider provider)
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
    public void draw(GL2 gl, Gizmo2DDrawList list, int viewportStartX,
                     int viewportStartY, int viewportWidth, int viewportHeight,
                     int surfaceWidth, int surfaceHeight)
    {
        if ( gl == null || list == null ) {
            return;
        }
        if ( surfaceWidth <= 0 || surfaceHeight <= 0 ) {
            int[] currentViewport = new int[4];

            gl.glGetIntegerv(GL.GL_VIEWPORT, currentViewport, 0);
            surfaceWidth = currentViewport[0] + currentViewport[2];
            surfaceHeight = currentViewport[1] + currentViewport[3];
        }
        gl.glPushAttrib(GL2.GL_ENABLE_BIT | GL2.GL_COLOR_BUFFER_BIT |
            GL2.GL_CURRENT_BIT | GL2.GL_LINE_BIT | GL2.GL_POLYGON_BIT |
            GL2.GL_SCISSOR_BIT | GL2.GL_TEXTURE_BIT | GL2.GL_VIEWPORT_BIT);
        gl.glViewport(0, 0, surfaceWidth, surfaceHeight);
        gl.glEnable(GL.GL_SCISSOR_TEST);
        gl.glScissor(viewportStartX, viewportStartY, viewportWidth, viewportHeight);
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        gl.glDisable(GL.GL_DEPTH_TEST);
        gl.glDisable(GL.GL_CULL_FACE);
        gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
        gl.glEnable(GL.GL_BLEND);
        gl.glBlendFunc(GL.GL_SRC_ALPHA, GL.GL_ONE_MINUS_SRC_ALPHA);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_MODULATE);
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        // Pixels of the viewport, from its upper left corner
        gl.glOrtho(-viewportStartX, surfaceWidth - viewportStartX,
            viewportStartY + viewportHeight, viewportStartY + viewportHeight - surfaceHeight,
            -1, 1);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glLoadIdentity();

        for ( Gizmo2DDrawList.Primitive p : list.getPrimitivesInDrawingOrder() ) {
            switch ( p.getKind() ) {
              case POLYGON -> drawVertices(gl, GL.GL_TRIANGLE_FAN, p);
              case LINE -> {
                gl.glLineWidth((float)p.getWidth());
                drawVertices(gl, GL.GL_LINES, p);
              }
              case LABEL -> drawLabel(gl, p);
            }
        }

        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPopMatrix();
        gl.glPopAttrib();
        for ( RGBAImageUncompressed image : labelImageCache.releaseUnused() ) {
            Jogl2ImageRenderer.unload(gl, image);
        }
    }

    private static void drawVertices(GL2 gl, int primitiveType,
                                     Gizmo2DDrawList.Primitive p)
    {
        ColorRgb c = p.getColor();

        gl.glColor4d(c.r(), c.g(), c.b(), p.getOpacity());
        gl.glBegin(primitiveType);
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            gl.glVertex2d(p.getX(i), p.getY(i));
        }
        gl.glEnd();
    }

    private void drawLabel(GL2 gl, Gizmo2DDrawList.Primitive p)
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

        Jogl2ImageRenderer.activate(gl, image);
        gl.glColor4d(1.0, 1.0, 1.0, 1.0);
        // The rows of the image go up: its first row is the lower one
        gl.glBegin(GL2.GL_QUADS);
        gl.glTexCoord2d(0, 0);
        gl.glVertex2d(x0, y1);
        gl.glTexCoord2d(1, 0);
        gl.glVertex2d(x1, y1);
        gl.glTexCoord2d(1, 1);
        gl.glVertex2d(x1, y0);
        gl.glTexCoord2d(0, 1);
        gl.glVertex2d(x0, y0);
        gl.glEnd();
        gl.glDisable(GL.GL_TEXTURE_2D);
    }

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    @param gl OpenGL context
    */
    public void disposeGlResources(GL2 gl)
    {
        for ( RGBAImageUncompressed image : labelImageCache.releaseAll() ) {
            Jogl2ImageRenderer.unload(gl, image);
        }
    }
}
