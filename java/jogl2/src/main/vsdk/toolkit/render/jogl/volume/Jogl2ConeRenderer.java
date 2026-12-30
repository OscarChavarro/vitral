//=   case support                                                          =

package vsdk.toolkit.render.jogl.volume;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2GL3;
import com.jogamp.opengl.glu.GLU;
import com.jogamp.opengl.glu.GLUquadric;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.mathCore.statistics.RenderingStatistics;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Cone;

import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

public class Jogl2ConeRenderer extends Jogl2Renderer {

    private static GLU glu = null;
    private static GLUquadric gluQuadric = null;

    private static void drawParts(GL2 gl, Cone cone)
    {
        double r1, r2, h;
        int slices = 16;

        r1 = cone.getBottomRadius();
        r2 = cone.getTopRadius();
        h = cone.getHeight();

        RenderingStatistics.accumulatePrimitiveCount(VSDK.TRIANGLE, 4*slices);

        glu.gluCylinder(gluQuadric, r1, r2, h, slices, 1);
        gl.glPushMatrix();
        gl.glRotated(180, 1, 0, 0);
        glu.gluDisk(gluQuadric, 0, r1, slices, 1);
        gl.glPopMatrix();

        if ( r2 > 0.0 ) {
            gl.glPushMatrix();
            gl.glTranslated(0, 0, h);
            glu.gluDisk(gluQuadric, 0, r1, slices, 1);
            gl.glPopMatrix();
        }

    }

    /**
    Generate OpenGL/JOGL primitives needed for the rendering of recieved
    Geometry object.
    */
    public static void draw(GL2 gl, Cone cone, Camera c, RendererConfiguration q)
    {
        if ( glu == null ) {
            glu = new GLU();
            gluQuadric = glu.gluNewQuadric();
        }

        if ( q.isSurfacesSet() ) {
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            drawParts(gl, cone);
        }

        if ( q.isWiresSet() ) {
            gl.glLineWidth(1);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
            drawParts(gl, cone);
        }

        if ( q.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, cone, q);
        }
        if ( q.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, cone, q);
        }
    }

}
