package vsdk.toolkit.render.jogl;


import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.render.CameraVolumePainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

public class Jogl4CameraRenderer extends Jogl4Renderer {
    public static Matrix4x4d activate(GL4 gl, Camera cam)
    {
        return cam.calculateProjectionMatrix();
    }

    public static Matrix4x4d activateCenter(GL4 gl, Camera cam)
    {
        Camera camera2 = new Camera(cam);
        camera2.setPosition(new Vector3Dd(0, 0, 0));
        camera2.setNearPlaneDistance(0.1);
        camera2.setFarPlaneDistance(10.0);
        return camera2.calculateProjectionMatrix();
    }

    public static void draw(GL4 gl, Camera cam)
    {
        Matrix4x4d projection = cam.calculateProjectionMatrix();
        draw(gl, cam, projection);
    }

    public static void draw(GL4 gl, Camera cam, Matrix4x4d projection)
    {
        Matrix4x4d model = cam.getRotation().withTranslation(cam.getPosition());
        Matrix4x4d modelViewProjection = projection.multiply(model);
        drawVolume(gl, cam, modelViewProjection);
    }

    /**
    Draws the viewing volume of a camera (see `CameraVolumePainter`).
    @param gl OpenGL context
    @param cam the camera
    @param mvp matrix that takes the space of the camera to clip space
    */
    public static void drawVolume(GL4 gl, Camera cam, Matrix4x4d mvp)
    {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        CameraVolumePainter.paint(lines, cam);
        Jogl4LineRenderer.drawLineList(gl, mvp, lines);
    }

    public static void dispose(GL4 gl)
    {
        Jogl4LineRenderer.release(gl);
    }
}
