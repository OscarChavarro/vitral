package vsdk.toolkit.render.androidgles20;

// Java classes
import java.util.ArrayList;

// Android classes: OpenGL ES 2.0
import android.opengl.GLES20;

// VitralSDK classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.Camera;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.media.image.Image;

public class AndroidGLES20SimpleBodyRenderer extends AndroidGLES20Renderer
{
    private static void drawCommon(SimpleBody b,
                            Camera c, RendererConfiguration q)
    {
        //-----------------------------------------------------------------
        // Activate current body transformation matrix
        Matrix4x4d R = b.getRotation();
        Matrix4x4d S = new Matrix4x4d();
        Matrix4x4d T = new Matrix4x4d();
        Vector3Dd p = b.getPosition();
        Vector3Dd s = b.getScale();

        S = S.scale(s);
        T = T.translation(p);
        Matrix4x4d M;

        M = T.multiply(R.multiply(S));
        glLoadIdentity();
        AndroidGLES20MatrixRenderer.activate(M);

        //-----------------------------------------------------------------
        // Activate current body material
        AndroidGLES20MaterialRenderer.activate(b.getMaterial());

        Image texture;

        texture = b.getTexture();

        if ( texture == null ) {
            q.setTexture(false);
        }

        if ( q.isTextureSet() ) {
            // Define texture parameters, including for further local
            // textures activated within JoglGeometryRenderers
            // Activate global texture
            if ( (texture != null) ) {
                AndroidGLES20ImageRenderer.activate(texture);
                
                GLES20.glActiveTexture(GLES20.GL_TEXTURE0);
                AndroidGLES20ImageRenderer.activate(texture);
                activateDefaultTextureParameters();
            }
        }

        //-----------------------------------------------------------------
        //RGBImageUncompressed nm = b.getNormalMapRgb();
        //if ( q.isBumpMapSet() && (nm != null) ) {
        //    Jogl2ImageRenderer.activateAsNormalMap(gl, nm, q);
        //}
    }

    public static void draw(SimpleBody b,
        Camera c, RendererConfiguration q)
    {
        RendererConfiguration q2 = q.clone();

        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        drawCommon(b, c, q2);
        AndroidGLES20GeometryRenderer.draw(b.getGeometry(), c, q2);
        glPopMatrix();
    }
}
