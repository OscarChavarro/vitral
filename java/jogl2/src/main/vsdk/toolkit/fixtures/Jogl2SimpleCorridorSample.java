package vsdk.toolkit.fixtures;

import com.jogamp.opengl.GL2;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

/**
Draws the `SimpleCorridorSample` of `base` in OpenGL immediate mode, with
back face culling and no lighting.
*/
public class Jogl2SimpleCorridorSample
{
    private final Gizmo3DDrawList triangles;

    public Jogl2SimpleCorridorSample()
    {
        triangles = new Gizmo3DDrawList();
        new SimpleCorridorSample().paint(triangles);
    }

    public void drawGL(GL2 gl)
    {
        gl.glEnable(GL2.GL_CULL_FACE);
        gl.glCullFace(GL2.GL_BACK);
        gl.glDisable(GL2.GL_LIGHTING);

        for ( Gizmo3DDrawList.Primitive p : triangles.getPrimitives() ) {
            gl.glBegin(GL2.GL_TRIANGLES);
            for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
                ColorRgb c = p.getColor(i);
                Vector3Dd v = p.getVertex(i);
                gl.glColor3d(c.r(), c.g(), c.b());
                gl.glVertex3d(v.x(), v.y(), v.z());
            }
            gl.glEnd();
        }
    }
}
