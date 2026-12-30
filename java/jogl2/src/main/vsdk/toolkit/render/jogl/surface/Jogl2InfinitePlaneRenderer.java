package vsdk.toolkit.render.jogl.surface;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2GL3;

// VitralSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2MatrixRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

public class Jogl2InfinitePlaneRenderer extends Jogl2Renderer {

    /**
    Generate OpenGL/JOGL primitives needed for the rendering of recieved
    Geometry object.
    */
    public static void draw(GL2 gl, InfinitePlane s, Camera c, RendererConfiguration q)
    {
        draw(gl, s, c, q, 10, 10);
    }

    public static void
    drawInfinitePlaneElements(GL2 gl, InfinitePlane s, int nx, int ny)
    {
        int i, j;
        double x, y;
        double dx, dy;
        dx = 20.0/((double)nx);
        dy = 20.0/((double)ny);

        Matrix4x4d R = new Matrix4x4d();

        Vector3Dd n = s.getNormal();
        double yaw = n.obtainSphericalThetaAngle();
        double pitch = Math.PI/2 - n.obtainSphericalPhiAngle();

        R = R.eulerAnglesRotation(yaw, pitch, 0);
        n = n.normalized();
        n = n.multiply(-s.getD());

        gl.glPushMatrix();
        gl.glTranslated(n.x(), n.y(), n.z());
        Jogl2MatrixRenderer.activate(gl, R);
        gl.glNormal3d(1, 0, 0);
        gl.glBegin(GL2.GL_QUADS);
        for ( i = 0, x = -5*dx; i < nx; i++, x+=dx ) {
            for ( j = 0, y = -5*dy; j < ny; j++, y+=dy ) {
                gl.glVertex3d(0, x, y);
                gl.glVertex3d(0, x+dx, y);
                gl.glVertex3d(0, x+dx, y+dy);
                gl.glVertex3d(0, x, y+dy);
            }
        }
        gl.glEnd();
        gl.glPopMatrix();
    }

    public static void draw(GL2 gl, InfinitePlane s, Camera c, RendererConfiguration q,
                            int slices, int stacks)
    {
        if ( q.isSurfacesSet() ) {
            Jogl2GeometryRenderer.prepareSurfaceQuality(gl, q);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            gl.glEnable(GL2GL3.GL_POLYGON_OFFSET_FILL);
            //gl.glPolygonOffset(1.0f, 1.0f);
            drawInfinitePlaneElements(gl, s, slices, stacks);
        }
        if ( q.isWiresSet() ) {
            gl.glDisable(GL2.GL_LIGHTING);
            gl.glDisable(GL.GL_CULL_FACE);
            gl.glShadeModel(GL2.GL_FLAT);

            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
            gl.glDisable(GL2GL3.GL_POLYGON_OFFSET_LINE);
            gl.glLineWidth(1.0f);

            // Warning: Change with configured color for borders
            gl.glColor3d(1, 1, 1);
            gl.glDisable(GL.GL_TEXTURE_2D);

            drawInfinitePlaneElements(gl, s, slices, stacks);
        }

        if ( q.isPointsSet() ) {
                //drawPoints(gl, s, slices, stacks);
        }
        if ( q.isNormalsSet() ) {
                //drawVertexNormals(gl, s, slices, stacks);
        }
        if ( q.isBoundingVolumeSet() ) {
                //Jogl2GeometryRenderer.drawMinMaxBox(gl, s, q);
        }
        if ( q.isSelectionCornersSet() ) {
                //Jogl2GeometryRenderer.drawSelectionCorners(gl, s, q);
        }
    }

}
