//=                                                            base version =

package vsdk.toolkit.render.jogl.surface;

// Basic Java classes
import java.util.ArrayList;
import java.nio.FloatBuffer;
import java.nio.IntBuffer;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GL2GL3;

// VitralSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.material.SimpleMaterial;

import vsdk.toolkit.render.jogl.Jogl2GeometryRenderer;
import vsdk.toolkit.render.jogl.Jogl2ImageRenderer;
import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl.Jogl2SimpleMaterialRenderer;

public class Jogl2TriangleMeshRenderer extends Jogl2Renderer {

    private static FloatBuffer vertexPositionsBuffer = null;
    private static FloatBuffer vertexNormalsBuffer = null;
    private static FloatBuffer vertexColorsBuffer = null;
    private static FloatBuffer vertexUvsBuffer = null;
    private static IntBuffer triangleIndicesBuffer = null;

    /**
    \todo  program this!
     * @param gl
     * @param mesh
     * @param quality
     * @param flip
     * @param selectedTriangles
    */
    public static void drawWithSelection(GL2 gl, TriangleMesh mesh,
                                         RendererConfiguration quality, 
                                         boolean flip,
                                         ArrayList<int[]> selectedTriangles) {
        draw(gl, mesh, quality, flip);
    }

    /**
    Generate OpenGL/JOGL primitives needed for the rendering of recieved
    Geometry object.

    \todo  Handle PHONG and BUMPMAPPING cases, via vertex/program shaders
     * @param gl
     * @param mesh
     * @param quality
     * @param flip
    */
    public static void
    draw(GL2 gl, TriangleMesh mesh, RendererConfiguration quality, boolean flip) {
        boolean withTextures = false;
        if ( mesh.getTextures() != null && mesh.getTextures().length > 0 ) {
            withTextures = true;
        }

        gl.glEnable(GL2.GL_NORMALIZE);

        //-----------------------------------------------------------------
        if ( quality.isBumpMapSet() ) {
            // Prepare bump mapping and shaders...
            
        }

        if ( quality.isSurfacesSet() ) {
            // This line doesn't make sense (as it will later reactivated),
            // but it is needed in some graphics cards/driver/os combinations
            // like AMD Athlon64 running 32 bit Fedora Core 6 with Nvidia C51
            gl.glDisable(GL2.GL_LIGHTING);
            //

            Jogl2GeometryRenderer.prepareSurfaceQuality(gl, quality);
            //gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            //gl.glEnable(GL2GL3.GL_POLYGON_OFFSET_FILL);
            //gl.glPolygonOffset(1.0f, 1.0f);
            if ( quality.isTextureSet() && withTextures ) {
                // drawSurfacesWithTexture can enable GL_TEXTURE_2D
                drawSurfacesWithTexture(gl, mesh, flip);
              }
              else {
                drawSurfacesWithoutTexture(gl, mesh, flip);
            }
        }
        if ( quality.isWiresSet() ) {
            gl.glDisable(GL2.GL_LIGHTING);
            gl.glDisable(GL.GL_CULL_FACE);
            gl.glShadeModel(GL2.GL_FLAT);

            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
            //gl.glDisable(GL2GL3.GL_POLYGON_OFFSET_LINE);
            gl.glLineWidth(1.0f);

            // Warning: Change with configured color for borders
            ColorRgb c = quality.getWireColor();
            gl.glColor3d(c.r(), c.g(), c.b());
            gl.glDisable(GL.GL_TEXTURE_2D);

            // Warning: pending definition of this behavior...
            drawSurfacesWithoutTexture(gl, mesh, flip);
/*
            if ( quality.isTextureSet() && withTextures ) {
                // drawSurfacesWithTexture can enable GL_TEXTURE_2D
                drawSurfacesWithTexture(gl, mesh, flip);
              }
              else {
                drawSurfacesWithoutTexture(gl, mesh, flip);
            }
*/
        }

        //- Drawing control of elements with no surface -------------------
        if ( quality.isPointsSet() ) {
            drawPoints(gl, mesh);
        }
        if ( quality.isNormalsSet() ) {
            drawVertexNormals(gl, mesh);
        }
        if ( quality.isTrianglesNormalsSet() ) {
            drawTriangleNormals(gl, mesh);
        }
        if ( quality.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, mesh, quality);
        }
        if ( quality.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, mesh, quality);
        }
    }

    public static void
    drawWithVertexArrays(GL2 gl, TriangleMesh mesh, RendererConfiguration quality, boolean flip) {

        //-----------------------------------------------------------------
        double vp[];
        double vn[];
        double vc[];
        double vt[];
        int t[];

        vp = mesh.getVertexPositions();
        vn = mesh.getVertexNormals();
        vc = mesh.getVertexColors();
        vt = mesh.getVertexUvs();
        t = mesh.getTriangleIndexes();

        vertexPositionsBuffer = null;
        vertexNormalsBuffer = null;
        vertexColorsBuffer = null;
        vertexUvsBuffer = null;

        vertexPositionsBuffer = cloneDoubleArrayToFloatBuffer(vp);
        if ( vn != null ) {
            if ( flip ) {
                vertexNormalsBuffer = cloneDoubleArrayToInvertedFloatBuffer(vn);
            }
            else {
                vertexNormalsBuffer = cloneDoubleArrayToFloatBuffer(vn);
            }
        }
        if ( vc != null ) {
            vertexColorsBuffer = cloneDoubleArrayToFloatBuffer(vc);
        }
        if ( vt != null ) {
            vertexUvsBuffer = cloneDoubleArrayToFloatBuffer(vt);
        }
        if ( t != null ) {
            triangleIndicesBuffer = cloneIntArrayToIntBuffer(t);
        }

        //-----------------------------------------------------------------
        boolean withTextures = false;
        if ( mesh.getTextures() != null && mesh.getTextures().length > 0 ) {
            withTextures = true;
        }

        gl.glEnable(GL2.GL_NORMALIZE);

        //-----------------------------------------------------------------
        if ( quality.isBumpMapSet() ) {
            // Prepare bump mapping and shaders...
            
        }

        if ( quality.isSurfacesSet() ) {
            // This line doesn't make sense (as it will later reactivated),
            // but it is needed in some graphics cards/driver/os combinations
            // like AMD Athlon64 running 32 bit Fedora Core 6 with Nvidia C51
            gl.glDisable(GL2.GL_LIGHTING);
            //

            Jogl2GeometryRenderer.prepareSurfaceQuality(gl, quality);
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_FILL);
            gl.glEnable(GL2GL3.GL_POLYGON_OFFSET_FILL);
            //gl.glPolygonOffset(1.0f, 1.0f);
            if ( quality.isTextureSet() && withTextures ) {
                // drawSurfacesWithTexture can enable GL_TEXTURE_2D
                drawSurfacesWithTexture(gl, mesh, flip);
              }
              else {
                drawSurfacesWithoutTextureWithVertexArrays(gl, mesh, flip);
            }
        }
        if ( quality.isWiresSet() ) {
            gl.glDisable(GL2.GL_LIGHTING);
            gl.glDisable(GL.GL_CULL_FACE);
            gl.glShadeModel(GL2.GL_FLAT);

            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2GL3.GL_LINE);
            gl.glDisable(GL2GL3.GL_POLYGON_OFFSET_LINE);
            gl.glLineWidth(1.0f);

            // Warning: Change with configured color for borders
            ColorRgb c = quality.getWireColor();
            gl.glColor3d(c.r(), c.g(), c.b());
            gl.glDisable(GL.GL_TEXTURE_2D);

            // Warning: pending definition of this behavior...
            drawSurfacesWithoutTextureWithVertexArrays(gl, mesh, flip);
/*
            if ( quality.isTextureSet() && withTextures ) {
                // drawSurfacesWithTexture can enable GL_TEXTURE_2D
                drawSurfacesWithTexture(gl, mesh, flip);
              }
              else {
                drawSurfacesWithoutTextureWithVertexArrays(gl, mesh, flip);
            }
*/
        }

        //- Drawing control of elements with no surface -------------------
        if ( quality.isPointsSet() ) {
            drawPoints(gl, mesh);
        }
        if ( quality.isNormalsSet() ) {
            drawVertexNormals(gl, mesh);
        }
        if ( quality.isTrianglesNormalsSet() ) {
            drawTriangleNormals(gl, mesh);
        }
        if ( quality.isBoundingVolumeSet() ) {
            Jogl2GeometryRenderer.drawMinMaxBox(gl, mesh, quality);
        }
        if ( quality.isSelectionCornersSet() ) {
            Jogl2GeometryRenderer.drawSelectionCorners(gl, mesh, quality);
        }
    }

    private static void drawPoints(GL2 gl, TriangleMesh mesh) {
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        // Warning: Change with configured color for point
        gl.glColor3d(1, 0, 0);
        gl.glPointSize(2.0f);

        //-----------------------------------------------------------------
        // Old method
        int i;
        int nv;
        double v[];

        nv = mesh.getNumVertices();
        v = mesh.getVertexPositions();

        gl.glBegin(GL.GL_POINTS);
        for ( i = 0; i < nv; i++ ) {
            gl.glVertex3d(v[3*i], v[3*i+1], v[3*i+2]);
        }
        gl.glEnd();

        // New method
/*
        gl.glEnableClientState(GL2.GL_VERTEX_ARRAY);
            gl.glVertexPointer(3, GL.GL_DOUBLE, 0, allocateVertexPositions(mesh.getVertexPositions()));
        gl.glDrawArrays(GL.GL_POINTS, 0, mesh.getNumVertices());
        gl.glDisableClientState(GL2.GL_VERTEX_ARRAY);
*/
        //-----------------------------------------------------------------
    }

    private static void drawVertexNormals(GL2 gl, TriangleMesh mesh) {
        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        // Warning: Change with configured color for vertex normals
        gl.glColor3d(1, 1, 0);
        gl.glLineWidth(1.0f);

        gl.glBegin(GL.GL_LINES);
        Vertex vertex = new Vertex(new Vector3Dd(), new Vector3Dd());
        int i;
        for ( i = 0; i < mesh.getNumVertices(); i++ ) {
            mesh.getVertexAt(i, vertex);
            Jogl2GeometryRenderer.drawVertexNormal(gl, vertex);
        }
        gl.glEnd();
    }

    private static void drawTriangleNormals(GL2 gl, TriangleMesh m) {
        double l = 0.15;

        gl.glDisable(GL2.GL_LIGHTING);
        gl.glDisable(GL.GL_TEXTURE_2D);
        // Warning: Change with configured color for surface normals
        gl.glColor3d(0.9, 0.9, 0.5);
        gl.glLineWidth(2.0f);

        gl.glBegin(GL.GL_LINES);
        double cx, cy, cz;
        double v[];
        double n[];
        int t[];
        v = m.getVertexPositions();
        n = m.getTriangleNormals();
        t = m.getTriangleIndexes();
        for ( int i = 0; i < m.getNumTriangles(); i++ ) {
            cx = (v[3*t[3*i]+0] + v[3*t[3*i+1]+0] + v[3*t[3*i+2]+0]) / 3;
            cy = (v[3*t[3*i]+1] + v[3*t[3*i+1]+1] + v[3*t[3*i+2]+1]) / 3;
            cz = (v[3*t[3*i]+2] + v[3*t[3*i+1]+2] + v[3*t[3*i+2]+2]) / 3;

            gl.glVertex3d(cx, cy, cz);
            gl.glVertex3d(cx + n[3*i+0] * l,
                          cy + n[3*i+1] * l,
                          cz + n[3*i+2] * l);
        }
        gl.glEnd();
    }

    private static void drawSurfacesWithoutTexture(GL2 gl, 
                                     TriangleMesh mesh, boolean flipNormals) {
        //-----------------------------------------------------------------
        // Note that glTexParameter and glTexEnv settings should be
        // configured before calling this method.

        //-----------------------------------------------------------------
        int nt;
        nt = mesh.getNumTriangles();
        if ( nt < 1 ) {
            Logger.reportMessage(null, VSDK.WARNING, 
                "Jogl2TriangleMeshRenderer.activate",
                               "Trying to draw mesh without triangles?");
            return;
        }
        int materialRanges[][] = mesh.getMaterialRanges();

        if ( materialRanges == null ) {
            drawRangeWithoutTexture(gl, mesh,
                                    0, nt, flipNormals);
            return;
        }

        int start = 0;
        int end = 0;
        int materialIndex;
        SimpleMaterial materialsArray[] = mesh.getMaterials();
        int i;
        for ( i = 0; i < materialRanges.length; i++ ) {
            end = materialRanges[i][0];
            materialIndex = materialRanges[i][1];
            if ( materialIndex >= 0 && materialIndex < materialsArray.length ) {
                Jogl2SimpleMaterialRenderer.activate(gl,
                    materialsArray[materialIndex]);
            }
            drawRangeWithoutTexture(gl, mesh, start, end, flipNormals);
            start = end;
        }
        if ( end <= nt ) {
            SimpleMaterial m = new SimpleMaterial();
            Jogl2SimpleMaterialRenderer.activate(gl, m);
            drawRangeWithoutTexture(gl, mesh, start, nt, flipNormals);
        }
    }

    private static void drawSurfacesWithoutTextureWithVertexArrays(GL2 gl, 
                                     TriangleMesh mesh, boolean flipNormals) {
        //-----------------------------------------------------------------
        // Note that glTexParameter and glTexEnv settings should be
        // configured before calling this method.

        //-----------------------------------------------------------------
        int nt;
        nt = mesh.getNumTriangles();
        if ( nt < 1 ) {
            Logger.reportMessage(null, VSDK.WARNING, 
                "Jogl2TriangleMeshRenderer.activate",
                               "Trying to draw mesh without triangles?");
            return;
        }
        int materialRanges[][] = mesh.getMaterialRanges();

        if ( materialRanges == null ) {
            drawRangeWithVertexArrays(gl, mesh,
                                      0, nt, flipNormals, false);
            return;
        }

        int start = 0;
        int end = 0;
        int materialIndex;
        SimpleMaterial materialsArray[] = mesh.getMaterials();
        int i;
        for ( i = 0; i < materialRanges.length; i++ ) {
            end = materialRanges[i][0];
            materialIndex = materialRanges[i][1];
            if ( materialIndex >= 0 && materialIndex < materialsArray.length ) {
                Jogl2SimpleMaterialRenderer.activate(gl,
                    materialsArray[materialIndex]);
            }
            drawRangeWithVertexArrays(gl, mesh, start, end, flipNormals, false);
            start = end;
        }
        if ( end <= nt ) {
            SimpleMaterial m = new SimpleMaterial();
            Jogl2SimpleMaterialRenderer.activate(gl, m);
            drawRangeWithVertexArrays(gl, mesh, start, nt, flipNormals, false);
        }
    }

    /**
    Note that current implementation only works for a TriangleMesh that
    contains both getMaterials() and getMaterialRanges() defined!

    Main algorithm is a mixed iterative advanced over 
    texturesRanges and materialsRanges arrays.
    */
    private static void
    drawSurfacesWithTexture(GL2 gl, TriangleMesh mesh, boolean flip) {
        // Support variables
        Image[] texturesArray = mesh.getTextures();
        SimpleMaterial materialsArray[] = mesh.getMaterials();
        int texturesRanges[][] = mesh.getTextureRanges();
        int materialsRanges[][] = mesh.getMaterialRanges();

        // Main cycle variables / cycle initialization
        int start = 0;
        int end;
        int it = 0;
        int im =  0;
        int currentTextureIndex;
        int currentMaterialIndex;
        int previousTextureIndex = -1;
        int previousMaterialIndex = -1;

        if ( materialsRanges == null ) {
            Logger.reportMessage(null, VSDK.WARNING, 
                "Jogl2TriangleMeshRenderer.drawSurfacesWithTexture",
                "Non implemented support for null materialsRanges.");
            return;
        }

        do {
            //- Cycle body ----------------------------------------------------
            end = Math.min(texturesRanges[it][0], materialsRanges[im][0]);
            currentTextureIndex = texturesRanges[it][1]-1;
            currentMaterialIndex = materialsRanges[im][1];

            if ( currentMaterialIndex != previousMaterialIndex ) {
                if ( currentMaterialIndex >= 0 ) {
                    Jogl2SimpleMaterialRenderer.activate(gl,
                        materialsArray[currentMaterialIndex]);
                }
                previousMaterialIndex = currentMaterialIndex;
            }
            if ( currentTextureIndex != previousTextureIndex ) {
                
                if ( currentTextureIndex >= 0 ) {
                    gl.glEnable(GL.GL_TEXTURE_2D);
                    Jogl2ImageRenderer.activate(gl,
                        texturesArray[currentTextureIndex]);
                    // Warning: Shoult this be here? or not ...
                    gl.glTexParameteri(GL2.GL_TEXTURE_2D,
                        GL.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
                    gl.glTexParameteri(GL2.GL_TEXTURE_2D,
                        GL.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
                    gl.glTexParameterf(GL2.GL_TEXTURE_2D,
                        GL.GL_TEXTURE_WRAP_S, GL2.GL_REPEAT);
                    gl.glTexParameterf(GL2.GL_TEXTURE_2D,
                        GL.GL_TEXTURE_WRAP_T, GL2.GL_REPEAT);
                    gl.glTexEnvf(GL2.GL_TEXTURE_ENV,
                        GL2.GL_TEXTURE_ENV_MODE, GL2.GL_MODULATE);
                }
                else {
                    gl.glDisable(GL.GL_TEXTURE_2D);
                }
                
                previousTextureIndex = currentTextureIndex;
            }

            if ( currentTextureIndex >= 0 ) {
                drawRangeWithTexture(gl, mesh, start, end, flip);
              }
              else {
                drawRangeWithoutTexture(gl, mesh, start, end, flip);
            }

            //- Cycle advancment ----------------------------------------------
            if ( texturesRanges[it][0] < materialsRanges[im][0] &&
                 it < texturesRanges.length ) {
                it++;
            }
            else if ( texturesRanges[it][0] > materialsRanges[im][0] &&
                 im < materialsRanges.length ) {
                im++;
            }
            else if ( texturesRanges[it][0] == materialsRanges[im][0] ) {
                if ( it < texturesRanges.length ) it++;
                if ( im < materialsRanges.length ) im++;
            }
            start = end;
        } while ( it < texturesRanges.length && im < materialsRanges.length );
    }

    private static void
    drawRangeWithTexture(GL2 gl, TriangleMesh mesh, 
                         int start, int end, boolean flipNormals) {
        Vertex v0, v1, v2;
        int t[];

        gl.glBegin(GL.GL_TRIANGLES);
        v0 = new Vertex(new Vector3Dd(), new Vector3Dd());
        v1 = new Vertex(new Vector3Dd(), new Vector3Dd());
        v2 = new Vertex(new Vector3Dd(), new Vector3Dd());
        t = mesh.getTriangleIndexes();
        for ( int i = start; i < end; i++ ) {
            mesh.getVertexAt(t[3*i], v0);
            mesh.getVertexAt(t[3*i+1], v1);
            mesh.getVertexAt(t[3*i+2], v2);

            if ( !flipNormals ) {
                gl.glNormal3d(v0.getNormal().x(), v0.getNormal().y(), v0.getNormal().z());
              }
              else {
                gl.glNormal3d(-v0.getNormal().x(), -v0.getNormal().y(), -v0.getNormal().z());
            }

            gl.glTexCoord2d(v0.getU(), v0.getV());
            gl.glVertex3d(v0.getPosition().x(), v0.getPosition().y(), v0.getPosition().z());
            if ( !flipNormals ) {
                gl.glNormal3d(v1.getNormal().x(), v1.getNormal().y(), v1.getNormal().z());
            }
            else {
                gl.glNormal3d(-v1.getNormal().x(), -v1.getNormal().y(), -v1.getNormal().z());
            }

            gl.glTexCoord2d(v1.getU(), v1.getV());
            gl.glVertex3d(v1.getPosition().x(), v1.getPosition().y(), v1.getPosition().z());
            if ( !flipNormals ) {
                gl.glNormal3d(v2.getNormal().x(), v2.getNormal().y(), v2.getNormal().z());
              }
              else {
                gl.glNormal3d(-v2.getNormal().x(), -v2.getNormal().y(), -v2.getNormal().z());
            }
            gl.glTexCoord2d(v2.getU(), v2.getV());

            gl.glVertex3d(v2.getPosition().x(), v2.getPosition().y(), v2.getPosition().z());
        }
        gl.glEnd();
    }

    private static void
    drawRangeWithoutTexture(GL2 gl, TriangleMesh mesh, 
                            int start, int end, boolean flipNormals) {
        Vertex v0, v1, v2;
        int t[];

        gl.glBegin(GL.GL_TRIANGLES);
        v0 = new Vertex(new Vector3Dd(), new Vector3Dd());
        v1 = new Vertex(new Vector3Dd(), new Vector3Dd());
        v2 = new Vertex(new Vector3Dd(), new Vector3Dd());
        t = mesh.getTriangleIndexes();
        for ( int i = start; i < end; i++ ) {
            if ( i >= t.length/3 ) {
                break;
            }
            mesh.getVertexAt(t[3*i], v0);
            mesh.getVertexAt(t[3*i+1], v1);
            mesh.getVertexAt(t[3*i+2], v2);

            //-----------------------------------------------------------------
            if ( !flipNormals ) {
                gl.glNormal3d(v0.getNormal().x(), v0.getNormal().y(), v0.getNormal().z());
              }
              else {
                gl.glNormal3d(-v0.getNormal().x(), -v0.getNormal().y(), -v0.getNormal().z());
            }
            gl.glVertex3d(v0.getPosition().x(), v0.getPosition().y(), v0.getPosition().z());

            //-----------------------------------------------------------------
            if ( !flipNormals ) {
                gl.glNormal3d(v1.getNormal().x(), v1.getNormal().y(), v1.getNormal().z());
            }
            else {
                gl.glNormal3d(-v1.getNormal().x(), -v1.getNormal().y(), -v1.getNormal().z());
            }
            gl.glVertex3d(v1.getPosition().x(), v1.getPosition().y(), v1.getPosition().z());

            //-----------------------------------------------------------------
            if ( !flipNormals ) {
                gl.glNormal3d(v2.getNormal().x(), v2.getNormal().y(), v2.getNormal().z());
              }
              else {
                gl.glNormal3d(-v2.getNormal().x(), -v2.getNormal().y(), -v2.getNormal().z());
            }
            gl.glVertex3d(v2.getPosition().x(), v2.getPosition().y(), v2.getPosition().z());
        }
        gl.glEnd();
    }

    private static void
    drawRangeWithVertexArrays(GL2 gl, TriangleMesh mesh, 
                              int start, int end, boolean flipNormals,
                              boolean withTexture) {
        if ( end <= start || mesh.getTriangleIndexes() == null ) {
            return;
        }

        //-----------------------------------------------------------------
        gl.glEnableClientState(GL2.GL_VERTEX_ARRAY);
        gl.glDisableClientState(GL2.GL_EDGE_FLAG_ARRAY);
        gl.glDisableClientState(GL2.GL_INDEX_ARRAY);
        gl.glDisableClientState(GL2.GL_SECONDARY_COLOR_ARRAY);
        gl.glDisableClientState(GL2.GL_FOG_COORD_ARRAY);
        if ( vertexNormalsBuffer == null ) {
            gl.glDisableClientState(GL2.GL_NORMAL_ARRAY);
        }
        else {
            gl.glEnableClientState(GL2.GL_NORMAL_ARRAY);
        }
        if ( vertexColorsBuffer == null ) {
            gl.glDisableClientState(GL2.GL_COLOR_ARRAY);
        }
        else {
            gl.glEnableClientState(GL2.GL_COLOR_ARRAY);
        }
        if ( vertexUvsBuffer == null || !withTexture ) {
            gl.glDisableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        }
        else {
            gl.glEnableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        }

        gl.glVertexPointer(3, GL.GL_FLOAT, 0, vertexPositionsBuffer);

        if ( vertexNormalsBuffer != null ) {
            gl.glNormalPointer(GL.GL_FLOAT, 0, vertexNormalsBuffer);
        }

        if ( vertexColorsBuffer != null ) {
            if ( vertexNormalsBuffer == null ) {
                gl.glDisable(GL2.GL_LIGHTING);
                gl.glDisable(GL2.GL_COLOR_MATERIAL);
            }
            else {
                gl.glEnable(GL2.GL_COLOR_MATERIAL);
                gl.glColorMaterial(GL.GL_FRONT_AND_BACK, GL2.GL_DIFFUSE);
            }
            gl.glColorPointer(3, GL.GL_FLOAT, 0, vertexColorsBuffer);
        }

        if ( vertexUvsBuffer != null && withTexture ) {
            gl.glTexCoordPointer(2, GL.GL_FLOAT, 0, vertexUvsBuffer);
        }

        //-----------------------------------------------------------------
        int info[] = new int[2];
        int block;

        gl.glGetIntegerv(GL2GL3.GL_MAX_ELEMENTS_INDICES, info, 0);
        block = info[0] / 3;

        //-----------------------------------------------------------------
        //int t[] = mesh.getTriangleIndexes();
        int i;
        for ( i = start; i+block < end; i += block ) {
            triangleIndicesBuffer.position(3*i);
            gl.glDrawElements(GL.GL_TRIANGLES, 3*block, GL.GL_UNSIGNED_INT, triangleIndicesBuffer);
        }
        if ( i < end ) {
            triangleIndicesBuffer.position(3*i);
            gl.glDrawElements(GL.GL_TRIANGLES, 3*(end-i), GL.GL_UNSIGNED_INT, triangleIndicesBuffer);
        }

        //-----------------------------------------------------------------
        gl.glDisableClientState(GL2.GL_VERTEX_ARRAY);
        gl.glDisableClientState(GL2.GL_EDGE_FLAG_ARRAY);
        gl.glDisableClientState(GL2.GL_INDEX_ARRAY);
        gl.glDisableClientState(GL2.GL_SECONDARY_COLOR_ARRAY);
        gl.glDisableClientState(GL2.GL_FOG_COORD_ARRAY);
        gl.glDisableClientState(GL2.GL_NORMAL_ARRAY);
        gl.glDisableClientState(GL2.GL_COLOR_ARRAY);
        gl.glDisableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
    }

}
