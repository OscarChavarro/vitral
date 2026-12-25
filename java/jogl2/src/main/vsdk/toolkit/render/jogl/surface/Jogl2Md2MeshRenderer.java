package vsdk.toolkit.render.jogl.surface;

// Java basic classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2GL3;

// VitralSDK classes
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.Md2FrameBuilder;

import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;

/**
 *
 * @author 
 */
public class Jogl2Md2MeshRenderer extends Jogl2Renderer {
    private static final double LINES_DEPTH_RANGE_FAR = 0.99995;
    private static final double POINTS_DEPTH_RANGE_FAR = 0.99990;

    //static int numFrame;
    //static float t=0; // Fraction of a frame.
    
    public static void initGL(GL2 gl, Md2Mesh md2Mesh){
//        int[] tex = new int[1];
//        
//        gl.glGenTextures(1, tex,1);
//        gl.glBindTexture(gl.GL_TEXTURE_2D, tex[0]);
        
//        Jogl2ImageRenderer.activate(gl, md2Mesh.skins[0]);
    }
    
    public static void draw(GL2 gl, Md2Mesh md2Mesh, RendererConfiguration quality){
        Md2FrameBuilder.Frame frame = Md2FrameBuilder.buildFrame(md2Mesh);
        if ( frame == null ) {
            return;
        }
        gl.glEnable(GL2.GL_NORMALIZE);
        boolean withTexture = md2Mesh.getSkins() != null &&
            md2Mesh.getSkins().length > 0 &&
            md2Mesh.getSkins()[0] != null;

        if ( quality.isSurfacesSet() ) {
            Jogl2GeometryRenderer.prepareSurfaceQuality(gl, quality);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            if ( quality.isTextureSet() && withTexture ) {
                Jogl2ImageRenderer.activate(gl, md2Mesh.getSkins()[0]);
                gl.glEnable(GL2.GL_TEXTURE_2D);
            }
            else {
                gl.glDisable(GL2.GL_TEXTURE_2D);
            }
            gl.glColor3d(0.8, 0.8, 0.8);
            drawGeometry(gl, frame);
        }

        if ( quality.isWiresSet() ) {
            gl.glPushAttrib(GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_ENABLE_BIT |
                GL2.GL_POLYGON_BIT | GL2.GL_CURRENT_BIT | GL2.GL_LIGHTING_BIT |
                GL2.GL_LINE_BIT);
            gl.glDisable(GL2.GL_LIGHTING);
            gl.glDisable(GL2.GL_TEXTURE_2D);
            gl.glDisable(GL.GL_CULL_FACE);
            gl.glShadeModel(GL2.GL_FLAT);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
            gl.glColor3d(1.0, 1.0, 1.0);
            gl.glLineWidth(1.0f);
            gl.glEnable(GL.GL_DEPTH_TEST);
            gl.glDepthFunc(GL.GL_LEQUAL);
            gl.glDepthMask(false);
            gl.glDepthRange(0.0, LINES_DEPTH_RANGE_FAR);
            drawGeometry(gl, frame);
            gl.glDepthRange(0.0, 1.0);
            gl.glDepthMask(true);
            gl.glPopAttrib();
        }

        if ( quality.isPointsSet() ) {
            gl.glPushAttrib(GL2.GL_DEPTH_BUFFER_BIT | GL2.GL_ENABLE_BIT |
                GL2.GL_POLYGON_BIT | GL2.GL_CURRENT_BIT | GL2.GL_LIGHTING_BIT |
                GL2.GL_POINT_BIT);
            gl.glDisable(GL2.GL_LIGHTING);
            gl.glDisable(GL2.GL_TEXTURE_2D);
            gl.glDisable(GL.GL_CULL_FACE);
            gl.glShadeModel(GL2.GL_FLAT);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_POINT);
            gl.glColor3d(1.0, 0.0, 0.0);
            gl.glPointSize(4.0f);
            gl.glEnable(GL.GL_DEPTH_TEST);
            gl.glDepthFunc(GL.GL_LEQUAL);
            gl.glDepthMask(false);
            gl.glDepthRange(0.0, POINTS_DEPTH_RANGE_FAR);
            drawGeometry(gl, frame);
            gl.glDepthRange(0.0, 1.0);
            gl.glDepthMask(true);
            gl.glPopAttrib();
        }
    }

    /**
    Draws the triangles of a pose, with their normals and texture
    coordinates.
    */
    private static void drawGeometry(GL2 gl, Md2FrameBuilder.Frame frame)
    {
        float[] p = frame.getPositions();
        float[] n = frame.getNormals();
        float[] uv = frame.getUvs();

        gl.glBegin(GL2.GL_TRIANGLES);
        for ( int i = 0; i < frame.getVertexCount(); i++ ) {
            gl.glNormal3d(n[i * 3], n[i * 3 + 1], n[i * 3 + 2]);
            gl.glTexCoord2d(uv[i * 2], uv[i * 2 + 1]);
            gl.glVertex3d(p[i * 3], p[i * 3 + 1], p[i * 3 + 2]);
        }
        gl.glEnd();
    }
}
