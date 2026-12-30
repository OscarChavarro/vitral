package vsdk.toolkit.render.jogl.volume;

import java.util.ArrayList;

import com.jogamp.opengl.GL2;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2MeshBuilder;
import vsdk.toolkit.render.jogl.Jogl2MeshRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

/**
Renders a `Prism` with the fixed function pipeline (OpenGL 2): it is tessellated by `GeometryTessellator` into
its walls (one flat quadrilateral per edge of the base) and its two caps (the
base triangulated by `Prism.triangulateBase`, so concave bases work), and
the mesh is cached by `Jogl2GeometryRenderer`, identified by the
parameters of the prism.
*/
public class Jogl2PrismRenderer extends Jogl2Renderer {
    private Jogl2PrismRenderer() {
    }

    /**
    Draws the prism, with the passes selected by the configuration (see
    `Jogl2MeshRenderer`), using the lights, material, texture and
    transformations of the current OpenGL state.

    @param gl OpenGL context
    @param prism prism to draw
    @param camera camera that views the prism
    @param quality bits of rendering configuration
    */
    public static void draw(GL2 gl, Prism prism, Camera camera,
        RendererConfiguration quality)
    {
        Jogl2GeometryRenderer.drawMesh(gl, prism, camera, quality);
    }
}
