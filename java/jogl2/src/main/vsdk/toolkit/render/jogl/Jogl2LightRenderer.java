package vsdk.toolkit.render.jogl;

// Java basic

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VitralSDK classes
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.LightGizmo3DPainter;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

public class Jogl2LightRenderer extends Jogl2Renderer {

    public static int supportedLightsInOpenGL = 8;
    private static double scale = 1.0;
    /// Half size of the cross of `draw`, before the scale
    private static final double CROSS_HALF_SIZE = 0.1;
    
    public static void deactivate(GL2 gl, Light l)
    {
        int lightNumber = l.getId();

        if ( lightNumber >= supportedLightsInOpenGL || lightNumber < 0 ) {
            return;
        }
        gl.glDisable(GL2.GL_LIGHT0 + lightNumber);
    }

    public static void activate(GL2 gl, Light l)
    {
        //-----------------------------------------------------------------
        float[] lightPosition=l.getPosition().exportToFloatArrayVector();
        float global_ambient[] = {0, 0, 0, 1};
        float global_twoside[] = {GL.GL_TRUE};  // WARNING: This is inefficient!
        int lightNumber = l.getId();

        if ( lightNumber >= supportedLightsInOpenGL || lightNumber < 0 ) {
            return;
        }

        lightPosition[3]=1.0f;
/*
        if ( l.getLightType() == LightType.DIRECTIONAL ) { // Why?
            lightPosition[3]=0;
        }
*/
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glLightModelfv(GL2.GL_LIGHT_MODEL_AMBIENT, global_ambient, 0);   // OJO! Esta
        gl.glLightModelfv(GL2.GL_LIGHT_MODEL_TWO_SIDE, global_twoside, 0);  // cableado!
        gl.glLightModeli(GL2.GL_LIGHT_MODEL_LOCAL_VIEWER, GL.GL_TRUE); // OJO: ?
        gl.glEnable(GL2.GL_LIGHTING);  // Is it right to have this here and re-set all the time?
        gl.glEnable(GL2.GL_LIGHT0 + lightNumber);

        // Light no longer carries a per-light ambient/diffuse/specular
        // triplet (that OpenGL fixed-function-pipeline model was dropped:
        // it has no physical analogue and every light used to hard-code
        // black ambient / white diffuse anyway, so only emission ever
        // varied). Reproduce the same constants here directly.
        float[] blackAmbient = {0, 0, 0, 1};
        float[] whiteDiffuse = {1, 1, 1, 1};
        gl.glLightfv(GL2.GL_LIGHT0 + lightNumber, GL2.GL_POSITION, lightPosition, 0);
        gl.glLightfv(GL2.GL_LIGHT0 + lightNumber, GL2.GL_AMBIENT, blackAmbient, 0);
        gl.glLightfv(GL2.GL_LIGHT0 + lightNumber, GL2.GL_DIFFUSE, whiteDiffuse, 0);
        gl.glLightfv(GL2.GL_LIGHT0 + lightNumber, GL2.GL_SPECULAR, l.getEmission().exportToFloatArrayVector(), 0);
        
/*
        gl.glLightf(GL2.GL_LIGHT0 + lightNumber, GL2.GL_CONSTANT_ATTENUATION, constantAtenuation);
        gl.glLightf(GL2.GL_LIGHT0 + lightNumber, GL2.GL_LINEAR_ATTENUATION, linearAtenuation);
        gl.glLightf(GL2.GL_LIGHT0 + lightNumber, GL2.GL_QUADRATIC_ATTENUATION, quadricAtenuation);
*/
        gl.glPopMatrix();
    }

    /**
    Draws the light as a cross of half size 0.1 times the scale, in its
    emission color (see `LightGizmo3DPainter.paintCross`).
    */
    public static void draw(GL2 gl, Light l)
    {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        LightGizmo3DPainter.paintCross(lines, l.getPosition(),
            CROSS_HALF_SIZE * scale, l.getEmission(),
            LightGizmo3DPainter.LINE_WIDTH);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
    }

    public static void turnOffAllLights(GL2 gl)
    {
        int i;

        for ( i = 0; i < supportedLightsInOpenGL; i++ ) {
            gl.glDisable(GL2.GL_LIGHT0 + i);
        }
    }

    /**
    @return the scale
    */
    public static double getScale() {
        return scale;
    }

    /**
    @param newScale the scale to set
    */
    public static void setScale(double newScale) {
        scale = newScale;
    }
    
}
