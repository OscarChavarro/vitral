import com.jogamp.opengl.GL2;

import vsdk.toolkit.render.jogl.Jogl2CameraRenderer;
import vsdk.toolkit.render.jogl.Jogl2SimpleBodyRenderer;
import vsdk.toolkit.render.jogl.Jogl2LightRenderer;

public class JoglSceneRenderer
{
    public static void draw(GL2 gl, Scene s)
    {
        gl.glEnable(gl.GL_DEPTH_TEST);
        gl.glDisable(gl.GL_LIGHTING);

        Jogl2CameraRenderer.activate(gl, s.getActiveCamera());

        //-----------------------------------------------------------------
        int i;

        for ( i = 0; i < s.getLights().size(); i++ ) {
            Jogl2LightRenderer.activate(gl, s.getLights().get(i));
                                      
        }

        for ( i = 0; i < s.getBodies().size(); i++ ) {
            Jogl2SimpleBodyRenderer.draw(gl, s.getBodies().get(i),
                                        s.getCamera(), s.getQualitySelection());
        }

        //-----------------------------------------------------------------
    }
}
