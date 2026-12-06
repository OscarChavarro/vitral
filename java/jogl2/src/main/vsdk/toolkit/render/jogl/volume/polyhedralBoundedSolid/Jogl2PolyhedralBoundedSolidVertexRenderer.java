//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid;

// JOGL classes
import com.jogamp.opengl.GL2;

// VitralSDK classes
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.material.RendererConfiguration;

import vsdk.toolkit.render.jogl.Jogl2Renderer;

public class Jogl2PolyhedralBoundedSolidVertexRenderer extends Jogl2Renderer
{
    public static void
    drawDebugVertices(GL2 gl,
                      PolyhedralBoundedSolid solid,
                      Camera camera,
                      RendererConfiguration quality)
    {
        // Vertex-id labels are painted in the example HUD, not here.
    }
}
