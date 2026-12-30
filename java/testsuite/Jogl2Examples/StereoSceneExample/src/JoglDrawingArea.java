import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLAutoDrawable;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.render.jogl.Jogl2StereoStrategyRenderer;
import vsdk.toolkit.render.jogl.Jogl2StereoStrategyCyclopeanZBufferRenderer;
import vsdk.toolkit.render.jogl.Jogl2StereoStrategyAutostereogramRenderer;

public class JoglDrawingArea implements GLEventListener
{
    private Jogl2StereoStrategyRenderer stereoStrategy;
    private StereoSceneExample parent;

    public JoglDrawingArea(Jogl2StereoStrategyRenderer stereoStrategy, StereoSceneExample parent)
    {
        this.stereoStrategy = stereoStrategy;
        this.parent = parent;
    }

    public JoglDrawingArea(StereoSceneExample parent)
    {
        stereoStrategy = null;
        this.parent = parent;
    }

    public void setStereoStrategy(Jogl2StereoStrategyRenderer stereoStrategy)
    {
        this.stereoStrategy = stereoStrategy;
    }

    public void drawCenterModel(GL2 gl)
    {
        parent.getScene().setActiveCamera(parent.getScene().getCamera());
        gl.glMatrixMode(gl.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glRotated(parent.getAngle(), 0, 0, 1);
        JoglSceneRenderer.draw(gl, parent.getScene());
    }

    public void drawLeftModel(GL2 gl)
    {
        //-----------------------------------------------------------------
        parent.getScene().getCamera().updateVectors();

        Vector3Dd l = new Vector3Dd(parent.getScene().getCamera().getLeft()).normalized();
        l = l.multiply(parent.getScene().getEyeDistance()/2.0);
        Vector3Dd p = new Vector3Dd(parent.getScene().getCamera().getPosition());

        parent.getScene().setActiveCamera(new Camera(parent.getScene().getCamera()));
        parent.getScene().getActiveCamera().setPosition(p.add(l));
        
        //-----------------------------------------------------------------
        Matrix4x4d R1;
        Matrix4x4d R2;
        Vector3Dd u;

        u = new Vector3Dd(parent.getScene().getCamera().getUp());

        R1 = parent.getScene().getCamera().getRotation();
        R2 = new Matrix4x4d();
        R2 = R2.axisRotation(-Math.toRadians(parent.getScene().getEyeTorsionAngle()), u);

        parent.getScene().getActiveCamera().setRotation(R2.multiply(R1));

        //-----------------------------------------------------------------
        gl.glMatrixMode(gl.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glRotated(parent.getAngle(), 0, 0, 1);
        JoglSceneRenderer.draw(gl, parent.getScene());
    }

    public void drawRightModel(GL2 gl)
    {
        //-----------------------------------------------------------------
        parent.getScene().getCamera().updateVectors();

        Vector3Dd l = new Vector3Dd(parent.getScene().getCamera().getLeft()).normalized();
        l = l.multiply(parent.getScene().getEyeDistance()/2.0);
        Vector3Dd p = new Vector3Dd(parent.getScene().getCamera().getPosition());

        parent.getScene().setActiveCamera(new Camera(parent.getScene().getCamera()));
        parent.getScene().getActiveCamera().setPosition(p.subtract(l));
        
        //-----------------------------------------------------------------
        Matrix4x4d R1;
        Matrix4x4d R2;
        Vector3Dd u;

        u = new Vector3Dd(parent.getScene().getCamera().getUp());

        R1 = parent.getScene().getCamera().getRotation();
        R2 = new Matrix4x4d();
        R2 = R2.axisRotation(Math.toRadians(parent.getScene().getEyeTorsionAngle()), u);

        parent.getScene().getActiveCamera().setRotation(R2.multiply(R1));

        //-----------------------------------------------------------------
        gl.glMatrixMode(gl.GL_MODELVIEW);
        gl.glLoadIdentity();
        gl.glRotated(parent.getAngle(), 0, 0, 1);
        JoglSceneRenderer.draw(gl, parent.getScene());
    }

    /** Called by drawable to initiate drawing */
    public void display(GLAutoDrawable drawable) {
        //-----------------------------------------------------------------
        GL2 gl = drawable.getGL().getGL2();

        gl.glClearColor(0.0f, 0.0f, 0.0f, 1);
        gl.glClear(gl.GL_COLOR_BUFFER_BIT);
        gl.glClear(gl.GL_DEPTH_BUFFER_BIT);

        //-----------------------------------------------------------------
        if ( parent.getAnimator() != null && parent.getAnimator().isAnimating() &&
             parent.isRotating() ) {
            parent.setAngle(parent.getAngle() + 1.0);
        }
        //-----------------------------------------------------------------
        if ( stereoStrategy == null ) {
            drawCenterModel(gl);
        }
        else if ( 
        stereoStrategy instanceof Jogl2StereoStrategyCyclopeanZBufferRenderer ||
        stereoStrategy instanceof Jogl2StereoStrategyAutostereogramRenderer
        ) {
            stereoStrategy.activateStereoMode(gl);
 
            if ( stereoStrategy.configureDefaultRightChannel(gl) ) {
                drawCenterModel(gl);
            }

            stereoStrategy.deactivateStereoMode(gl);
        }
        else {
            stereoStrategy.activateStereoMode(gl);
 
            if ( stereoStrategy.configureDefaultRightChannel(gl) ) {
                drawRightModel(gl);
                gl.glClear(gl.GL_DEPTH_BUFFER_BIT);
            }

            if ( stereoStrategy.configureDefaultLeftChannel(gl) ) {
                drawLeftModel(gl);
            }

            stereoStrategy.deactivateStereoMode(gl);
        }
    }

    /** Not used method, but needed to instanciate GLEventListener */
    public void init(GLAutoDrawable drawable) {
        ;
    }

    /** Not used method, but needed to instanciate GLEventListener */
    public void displayChanged(GLAutoDrawable drawable, boolean a, boolean b) {
        ;
    }

    /** Not used method, but needed to instanciate GLEventListener */
    public void dispose(GLAutoDrawable drawable)
    {
        ;
    }

    /** Called to indicate the drawing surface has been moved and/or resized */
    public void reshape(GLAutoDrawable drawable,
                        int x,
                        int y,
                        int width,
                        int height) {
        GL2 gl = drawable.getGL().getGL2();
        gl.glViewport(0, 0, width, height);
    }

}
