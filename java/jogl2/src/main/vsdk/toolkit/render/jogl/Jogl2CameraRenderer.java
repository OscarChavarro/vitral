package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.render.CameraVolumePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

public class Jogl2CameraRenderer extends Jogl2Renderer
{
    public static void activate(GL2 gl, Camera cam)
    {
        Matrix4x4d R;

        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        R = cam.calculateProjectionMatrix();
        Jogl2MatrixRenderer.activate(gl, R);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
    }

    public static void activateCenter(GL2 gl, Camera cam)
    {
        Matrix4x4d R;
        Camera camera2 = new Camera(cam);
        Vector3Dd neweye;

        neweye = new Vector3Dd(0, 0, 0);
        camera2.setPosition(neweye);
        camera2.setNearPlaneDistance(0.1);
        camera2.setFarPlaneDistance(10.0);
        gl.glMatrixMode(GL2.GL_PROJECTION);
        gl.glLoadIdentity();
        R = camera2.calculateProjectionMatrix();
        Jogl2MatrixRenderer.activate(gl, R);
        gl.glMatrixMode(GL2.GL_MODELVIEW);
    }

    public static void drawVolume(GL2 gl, Camera cam)
    {
        // This line causes problems on some drivers!
        //gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        gl.glShadeModel(GL2.GL_FLAT);

        // Viewing volume (see `CameraVolumePainter`)
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        CameraVolumePainter.paint(lines, cam);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
    }

    public static void draw(GL2 gl, Camera cam)
    {
        gl.glMatrixMode(GL2.GL_MODELVIEW);
        gl.glPushMatrix();

        Matrix4x4d R = cam.getRotation();
        Vector3Dd p = cam.getPosition();
        R = R.withTranslation(p);

        Jogl2MatrixRenderer.activate(gl, R);
        drawVolume(gl, cam);
        gl.glPopMatrix();
    }

}
