package vsdk.toolkit.render.jogl.volume;

import com.jogamp.opengl.GL2;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl2MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

/**
Renders a `Tube` with the fixed function pipeline (OpenGL 2): it is tessellated by `GeometryTessellator` into
its external wall, its internal wall (with normals towards the axis) and its
annular caps, and the mesh is cached by `Jogl2GeometryRenderer`, identified by
the parameters of the tube. A washer (height 0) is a double sided annulus.
*/
public class Jogl2TubeRenderer extends Jogl2Renderer {

    private Jogl2TubeRenderer() {
    }

    /**
    Draws the tube, with the passes selected by the configuration (see
    `Jogl2MeshRenderer`), using the lights, material, texture and
    transformations of the current OpenGL state.

    @param gl OpenGL context
    @param tube tube to draw
    @param camera camera that views the tube
    @param quality bits of rendering configuration
    */
    public static void draw(GL2 gl, Tube tube, Camera camera,
        RendererConfiguration quality)
    {
        Jogl2GeometryRenderer.drawMesh(gl, tube, camera, quality);
    }
}
