package vitral.application;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.render.androidgles20.AndroidGLES20SimpleBodyRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20CameraRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20Renderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20LightRenderer;
import vsdk.toolkit.render.androidgles20.AndroidGLES20MatrixRenderer;

public class AndroidGLES20SceneRenderer extends AndroidGLES20Renderer
{
    private static void drawBase(Scene scene, Camera c, RendererConfiguration r)
    {
        int i;
        ArrayList<SimpleBody> bodies = scene.getScene().getSimpleBodies();
        SimpleBody gi;
        RendererConfiguration r2 = r.clone();

        for ( i = 0; i < bodies.size(); i++ ) {
            gi = bodies.get(i);
            
            if ( i == scene.getSelectedObjectIndex() ) {
                r2.setSelectionCorners(true);
            }
            else {
                r2.setSelectionCorners(false);
            }
            
            glPushMatrix();
            AndroidGLES20SimpleBodyRenderer.draw(gi, c, r2);
            glPopMatrix();
        }
    }

    public static void draw(Scene s, RendererConfiguration r)
    {
        AndroidGLES20CameraRenderer.activate(s.getCamera());

        glMatrixMode(GL_MODELVIEW);

        for ( int i = 0; i < s.getScene().getLights().size(); i++ ) {
            AndroidGLES20LightRenderer.draw(s.getScene().getLights().get(i));
            AndroidGLES20LightRenderer.activate(s.getScene().getLights().get(i));
        }
        
        glPushMatrix();
        drawBase(s, s.getCamera(), r);
        glPopMatrix();
    }
}
