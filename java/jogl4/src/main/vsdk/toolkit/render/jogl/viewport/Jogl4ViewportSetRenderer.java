package vsdk.toolkit.render.jogl.viewport;

import java.util.IdentityHashMap;
import java.util.Map;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.render.LabelImageProvider;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl4Gizmo3DDrawListRenderer;
import vsdk.toolkit.render.viewport.ViewportDecorationPainter;
import vsdk.toolkit.gui.viewport.Viewport;
import vsdk.toolkit.gui.viewport.ViewportSet;

/**
JOGL presentation of a `ViewportSet`: it activates the GL viewport of each
`Viewport`, draws the lines bordering them (highlighting the selected one)
and delegates the drawing of the scene inside each viewport to a
`ViewRenderer`.

There is one renderer for each `ViewportSet`, so an application working with
several displays uses one renderer per display. The model is injected in the
constructor, and it is not modified by the rendering, except for the pixel
areas of the viewports, which depend on the GL surface size.
*/
public class Jogl4ViewportSetRenderer
{
    public interface ViewRenderer
    {
        void configureView(Jogl4ViewportWindow view);
        void drawView(GL4 gl, Jogl4ViewportWindow view);
    }

    private final ViewportSet viewportSet;
    private final ViewRenderer viewRenderer;
    private final LabelImageProvider labelImageProvider;
    private final Map<Viewport, Jogl4ViewportWindow> windows;

    public Jogl4ViewportSetRenderer(ViewportSet viewportSet,
                                   LabelImageProvider labelImageProvider,
                                   ViewRenderer viewRenderer)
    {
        this.viewportSet = viewportSet;
        this.labelImageProvider = labelImageProvider;
        this.viewRenderer = viewRenderer;
        this.windows = new IdentityHashMap<Viewport, Jogl4ViewportWindow>();
    }

    public ViewportSet getViewportSet()
    {
        return viewportSet;
    }

    /**
    @param viewport a viewport of the rendered set
    @return the JOGL window holding the drawing resources of the viewport
    */
    public Jogl4ViewportWindow getWindow(Viewport viewport)
    {
        Jogl4ViewportWindow window = windows.get(viewport);

        if ( window == null ) {
            window = new Jogl4ViewportWindow(viewportSet, viewport, labelImageProvider);
            windows.put(viewport, window);
        }
        return window;
    }

    /**
    @return the window of the selected viewport, or null if the set is empty
    */
    public Jogl4ViewportWindow getSelectedWindow()
    {
        Viewport viewport = viewportSet.getSelectedViewport();

        if ( viewport == null ) {
            return null;
        }
        return getWindow(viewport);
    }

    /**
    PRE: glViewport is set to the full set area.
    @param gl
    @param fullScreenGuiMode true if the GUI is in full screen mode
    */
    public void draw(GL4 gl, boolean fullScreenGuiMode)
    {
        forgetRemovedViewports();

        if ( viewportSet.countActiveViewports() == 1 && fullScreenGuiMode ) {
            drawSelectedViewFullScreen(gl);
        }
        else {
            drawMultipleViews(gl);
        }
    }

    /**
    Releases the OpenGL resources of all the windows.
    PRE: the OpenGL context is current and about to be destroyed (i.e. from
    `GLEventListener.dispose`).
    @param gl
    */
    public void disposeGlResources(GL4 gl)
    {
        for ( Jogl4ViewportWindow window : windows.values() ) {
            window.disposeGlResources(gl);
        }
    }

    /**
    Forgets the OpenGL resources of all the windows, because the context that
    owned them no longer exists (i.e. from `GLEventListener.init` of a new
    context, as happens when the GUI is rebuilt). They are created again when
    needed.
    */
    public void invalidateGlResources()
    {
        for ( Jogl4ViewportWindow window : windows.values() ) {
            window.invalidateGlResources();
        }
    }

    private void forgetRemovedViewports()
    {
        if ( windows.size() > viewportSet.getViewportCount() ) {
            windows.keySet().retainAll(viewportSet.getViewports());
        }
    }

    private void drawMultipleViews(GL4 gl)
    {
        for ( Viewport viewport : viewportSet.getViewports() ) {
            drawBorder(gl, viewport);
        }

        for ( Viewport viewport : viewportSet.getViewports() ) {
            if ( !viewport.isActive() ) {
                continue;
            }

            Jogl4ViewportWindow view = getWindow(viewport);
            activateViewport(gl, viewport);
            if ( view.isSelected() ) {
                viewRenderer.configureView(view);
            }
            viewRenderer.drawView(gl, view);
            view.drawTitle(gl);
        }
    }

    private void drawSelectedViewFullScreen(GL4 gl)
    {
        for ( Viewport viewport : viewportSet.getViewports() ) {
            if ( !viewport.isActive() || !viewportSet.isSelected(viewport) ) {
                continue;
            }

            Jogl4ViewportWindow view = getWindow(viewport);
            activateViewport(gl, viewport);
            gl.glViewport(0, 0, viewportSet.getSizeXInPixels(), viewportSet.getSizeYInPixels());
            viewRenderer.configureView(view);
            viewRenderer.drawView(gl, view);
            view.drawTitle(gl);
        }
    }

    private void activateViewport(GL4 gl, Viewport viewport)
    {
        viewport.updatePixelArea(viewportSet.getSizeXInPixels(), viewportSet.getSizeYInPixels());
        gl.glViewport(viewport.getPixelStartX(), viewport.getPixelStartY(),
            viewport.getPixelSizeX(), viewport.getPixelSizeY());
    }

    /**
    Draws the line bordering a viewport, in a highlight color if the viewport
    is the selected one (see `ViewportDecorationPainter.paintBorder`).
    PRE: glViewport is set to the full set area.
    */
    private void drawBorder(GL4 gl, Viewport viewport)
    {
        Gizmo3DDrawList border = new Gizmo3DDrawList();

        ViewportDecorationPainter.paintBorder(border, viewportSet, viewport);
        if ( border.getPrimitives().isEmpty() ) {
            return;
        }
        gl.glDisable(GL4.GL_DEPTH_TEST);
        Jogl4Gizmo3DDrawListRenderer.draw(gl, border, Matrix4x4d.identityMatrix());
        gl.glEnable(GL4.GL_DEPTH_TEST);
    }
}
