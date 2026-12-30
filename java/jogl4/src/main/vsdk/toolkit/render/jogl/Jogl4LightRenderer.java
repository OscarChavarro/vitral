package vsdk.toolkit.render.jogl;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.gui.gizmo.LightGizmoStyle;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.LightGizmo3DPainter;

public class Jogl4LightRenderer extends Jogl4Renderer
{
    private static final LinkedHashMap<Integer, Light> ACTIVE_LIGHTS =
        new LinkedHashMap<Integer, Light>();
    private static double scale = 1.0;

    public static void activate(GL gl, Light light)
    {
        if ( light == null ) {
            return;
        }
        ACTIVE_LIGHTS.put(light.getId(), light.copy());
    }

    /**
    Forgets all the lights activated so far, so `getActiveLights` reports
    the default light until other lights are activated.
    @param gl OpenGL context
    */
    public static void deactivateAll(GL gl)
    {
        ACTIVE_LIGHTS.clear();
    }

    public static void draw(GL gl, Light light)
    {
        draw(gl, light, null, LightGizmoStyle.CROSS);
    }

    public static void draw(GL gl, Light light, Camera camera)
    {
        draw(gl, light, camera, LightGizmoStyle.CROSS);
    }

    public static void draw(GL gl, Light light, Camera camera,
                            LightGizmoStyle lightGizmoStyle)
    {
        if ( gl == null || !gl.isGL4() ) {
            return;
        }
        draw(gl.getGL4(), light, camera, lightGizmoStyle);
    }

    public static void draw(GL4 gl, Light light, Camera camera)
    {
        draw(gl, light, camera, LightGizmoStyle.CROSS);
    }

    public static void draw(GL4 gl, Light light, Camera camera,
                            LightGizmoStyle lightGizmoStyle)
    {
        draw(gl, light, camera, lightGizmoStyle, false);
    }

    /**
    Draws the gizmo of a light. A selected light is drawn in the selection
    color and with thicker lines, instead of with its own emission color.
    @param gl OpenGL context
    @param light light to draw
    @param camera camera that views the light
    @param lightGizmoStyle shape of the gizmo
    @param selected true if the light is selected
    */
    public static void draw(GL4 gl, Light light, Camera camera,
                            LightGizmoStyle lightGizmoStyle, boolean selected)
    {
        if ( gl == null || light == null ) {
            return;
        }
        int[] viewport = new int[4];
        gl.glGetIntegerv(GL4.GL_VIEWPORT, viewport, 0);

        int viewportWidth = Math.max(viewport[2], 1);
        int viewportHeight = Math.max(viewport[3], 1);
        Matrix4x4d modelViewProjection = Matrix4x4d.identityMatrix();

        if ( camera != null ) {
            camera.updateViewportResize(viewportWidth, viewportHeight);
            modelViewProjection = camera.calculateProjectionMatrix();
        }
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        LightGizmo3DPainter.paint(lines, light, camera, lightGizmoStyle,
            selected, viewportWidth, viewportHeight, scale);
        Jogl4LineRenderer.drawLineList(gl, modelViewProjection, lines);
    }

    public static double getScale()
    {
        return scale;
    }

    public static void setScale(double newScale)
    {
        scale = newScale;
    }

    public static List<Light> getActiveLights()
    {
        if ( ACTIVE_LIGHTS.isEmpty() ) {
            ArrayList<Light> defaults = new ArrayList<Light>();
            defaults.add(defaultLight());
            return defaults;
        }

        ArrayList<Light> out = new ArrayList<Light>();
        for ( Light light : ACTIVE_LIGHTS.values() ) {
            out.add(light.copy());
        }
        return out;
    }

    private static Light defaultLight()
    {
        Light light = new PointLight(new Vector3Dd(10, 10, 10),
            new ColorRgb(1, 1, 1));
        light.setId(0);
        return light;
    }
}
