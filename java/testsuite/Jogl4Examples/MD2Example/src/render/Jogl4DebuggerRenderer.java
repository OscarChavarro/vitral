package render;

import com.jogamp.opengl.GL4;
import com.jogamp.opengl.GLAutoDrawable;
import model.DebuggerModel;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelection;
import vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry;
import vsdk.toolkit.render.jogl.Jogl4LightRenderer;
import vsdk.toolkit.gui.gizmo.LightGizmoStyle;
import vsdk.toolkit.render.jogl.surface.Jogl4Md2MeshRenderer;

/**
Draws the scene of `Md2AssetViewer`: the MD2 mesh lit by the first light,
the element of the model the host selected, the lights as billboards, and
the HUD. While an element is selected, the mesh is drawn with an opacity of
`Jogl4Md2ViewerSelectionRenderer.SURFACE_OPACITY` over a first pass of the
selection, so the parts of the selection that the model hides show through.
*/
public class Jogl4DebuggerRenderer {
    private final DebuggerModel model;
    private final Jogl4DebuggerHudRenderer hudRenderer;

    public Jogl4DebuggerRenderer(DebuggerModel model)
    {
        this.model = model;
        this.hudRenderer = new Jogl4DebuggerHudRenderer(model);
    }

    public void init(GLAutoDrawable drawable)
    {
        Jogl4Md2MeshRenderer.initGL(drawable.getGL().getGL4(), model.getMd2Mesh());
        hudRenderer.init(drawable);
    }

    public void display(GLAutoDrawable drawable)
    {
        GL4 gl = drawable.getGL().getGL4();

        gl.glEnable(GL4.GL_DEPTH_TEST);
        gl.glClearColor(0.5f, 0.5f, 0.9f, 1.0f);
        gl.glClear(GL4.GL_COLOR_BUFFER_BIT);
        gl.glClear(GL4.GL_DEPTH_BUFFER_BIT);
        Md2ViewerSelection selection = model.getSelection();
        Md2ViewerSelectionGeometry geometry = selection == null ? null :
            Md2ViewerSelectionGeometry.build(model.getMd2Mesh(), selection);
        if ( model.getLights() != null && !model.getLights().isEmpty() &&
             model.getMd2Mesh().getNumFrames() > 0 ) {
            if ( geometry != null ) {
                Jogl4Md2ViewerSelectionRenderer.drawUnderlay(gl,
                    model.getCamera(), geometry);
                Jogl4Md2ViewerSelectionRenderer.beginTranslucentSurface(gl);
            }
            Jogl4Md2MeshRenderer.draw(
                gl,
                model.getMd2Mesh(),
                model.getCamera(),
                model.getLights().get(0),
                model.getQualitySelection(),
                model.getX());
            if ( geometry != null ) {
                Jogl4Md2ViewerSelectionRenderer.endTranslucentSurface(gl);
                Jogl4Md2ViewerSelectionRenderer.draw(gl, model.getCamera(),
                    geometry);
            }

            for ( Light light : model.getLights() ) {
                if ( light != null ) {
                    Jogl4LightRenderer.draw(gl, light, model.getCamera(), LightGizmoStyle.OMNI_BILLBOARD);
                }
            }
        }
        hudRenderer.draw(drawable, geometry);
    }

    public void reshape(GLAutoDrawable drawable, int width, int height)
    {
        GL4 gl = drawable.getGL().getGL4();
        gl.glViewport(0, 0, width, height);
        model.getCamera().updateViewportResize(width, height);
        hudRenderer.updateViewportSize(width, height);
    }

    public void dispose(GLAutoDrawable drawable)
    {
        Jogl4Md2MeshRenderer.dispose(drawable.getGL().getGL4());
        hudRenderer.dispose(drawable);
    }
}
