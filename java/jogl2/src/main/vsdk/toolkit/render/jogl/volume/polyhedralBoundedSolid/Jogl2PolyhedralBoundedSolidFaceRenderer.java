//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.render.jogl.volume.polyhedralBoundedSolid;

// JOGL classes
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.glu.GLU;
import com.jogamp.opengl.glu.GLUtessellator;

// Vitral classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.render.PolyhedralBoundedSolidDebugPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

import vsdk.toolkit.render.jogl.Jogl2Renderer;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;
import vsdk.toolkit.render.jogl._JoglPolygonTesselatorRoutines;

public class Jogl2PolyhedralBoundedSolidFaceRenderer extends Jogl2Renderer
{
    private static GLU glu;
    private static _JoglPolygonTesselatorRoutines tessellateProcessor;
    static {
        tessellateProcessor = null;
    }

    /**
    Draws the boundary of a face drawn as boundary only (see
    `PolyhedralBoundedSolidDebugPainter.isDrawnAsBoundaryOnly`).
    */
    private static void drawFaceBoundary(GL2 gl,
        _PolyhedralBoundedSolidFace face)
    {
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintFaceBoundary(list, face);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, list);
    }

    public static void
    drawSurfaces(GL2 gl, PolyhedralBoundedSolid solid)
    {
        int i;
        int j;

        //- Prepare tesselator --------------------------------------------
        if ( tessellateProcessor == null ) {
            tessellateProcessor =
                new _JoglPolygonTesselatorRoutines(gl, glu);
        }

        GLUtessellator tesselator;

        //- Draw solid faces one by one -----------------------------------
        gl.glCullFace(GL.GL_BACK);
        gl.glEnable(GL.GL_CULL_FACE);

        //-----------------------------------------------------------------
        Vector3Dd p0;
        Vector3Dd n;
        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            // Logic
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( PolyhedralBoundedSolidDebugPainter.isDrawnAsBoundaryOnly(face) ) {
                // Its boundary is drawn with the overlays
                continue;
            }
            if ( face.getContainingPlane() != null ) {
                n = face.getContainingPlane().getNormal();
                gl.glNormal3d(n.x(), n.y(), n.z());
            }

            // Count used vertex for current face
            int totalNumberOfPoints = 0;

            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop;
                _PolyhedralBoundedSolidHalfEdge he;
                _PolyhedralBoundedSolidHalfEdge heStart;
                loop = face.getBoundariesList().get(j);
                he = loop.getBoundaryStartHalfEdge();
                if ( he == null ) {
                    continue;
                }
                heStart = he;
                do {
                    // Logic
                    he = he.next();
                    if ( he == null  ) {
                        // Loop is not closed!
                        break;
                    }
                    // Counting
                    totalNumberOfPoints++;
                } while( he != heStart );
            }

            tessellateFace(gl, face, totalNumberOfPoints);
        }
    }

    private static void tessellateFace(GL2 gl, _PolyhedralBoundedSolidFace face,
                                       int totalNumberOfPoints)
    {
        GLUtessellator tesselator;
        int count;
        int j;
        double list[][]; // JOGL GLU Tesselator needs a vertex memory
        Vector3Dd p0;

        tesselator = GLU.gluNewTess();
        list = new double[totalNumberOfPoints][3];
        count = 0;
        GLU.gluTessCallback(tesselator,
            GLU.GLU_TESS_VERTEX, tessellateProcessor);
        GLU.gluTessCallback(tesselator,
            GLU.GLU_TESS_BEGIN, tessellateProcessor);
        GLU.gluTessCallback(tesselator,
            GLU.GLU_TESS_END, tessellateProcessor);
        GLU.gluTessCallback(tesselator,
            GLU.GLU_TESS_ERROR, tessellateProcessor);
        GLU.gluTessBeginPolygon(tesselator, null);

        // Face polygon generation via JOGL GLU tesselator
        for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidLoop loop;
            _PolyhedralBoundedSolidHalfEdge he;
            _PolyhedralBoundedSolidHalfEdge heStart;

            GLU.gluTessBeginContour(tesselator);

            loop = face.getBoundariesList().get(j);
            he = loop.getBoundaryStartHalfEdge();
            if ( he == null ) {
                continue;
            }

            heStart = he;
            do {
                // Logic
                he = he.next();
                if ( he == null ) {
                    // Loop is not closed!
                    break;
                }

                // Draw polygon parts
                p0 = he.getStartingVertex().getPosition();
                list[count][0] = p0.x();
                list[count][1] = p0.y();
                list[count][2] = p0.z();
                GLU.gluTessVertex(tesselator, list[count], 0, list[count]);
                count++;

            } while( he != heStart );

            GLU.gluTessEndContour(tesselator);
        }

        GLU.gluTessEndPolygon(tesselator);
        GLU.gluDeleteTess(tesselator);
    }

    /**
    Draws the half edges of a face, or of all of them, as curved arrows (see
    `PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries`).
    */
    public static void
    drawDebugFaceBoundary(GL2 gl, PolyhedralBoundedSolid solid, int faceIndex)
    {
        Gizmo3DDrawList list = new Gizmo3DDrawList();

        PolyhedralBoundedSolidDebugPainter.paintFaceBoundaries(list, solid,
            faceIndex);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, list);
    }

    public static void
    drawDebugFace(GL2 gl, PolyhedralBoundedSolid solid, int faceIndex)
    {
        //- Draw face boundaries, one for each loop -----------------------
        int i;
        int j;

        //- Prepare tesselator --------------------------------------------
        if ( tessellateProcessor == null ) {
            glu = new GLU();
            tessellateProcessor =
                new _JoglPolygonTesselatorRoutines(gl, glu);
        }

        //- Draw solid faces one by one -----------------------------------
        gl.glCullFace(GL.GL_BACK);
        gl.glEnable(GL.GL_CULL_FACE);
        //gl.glPolygonOffset(-1.0f, 1.0f);

        //-----------------------------------------------------------------
        Vector3Dd n;
        for ( i = faceIndex;
              i >= 0 && i == faceIndex && i < solid.getPolygonsList().size();
              i++ ) {
            // Logic
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( PolyhedralBoundedSolidDebugPainter.isDrawnAsBoundaryOnly(face) ) {
                drawFaceBoundary(gl, face);
                continue;
            }
            if ( face.getContainingPlane() != null ) {
                n = face.getContainingPlane().getNormal();
                gl.glNormal3d(n.x(), n.y(), n.z());
            }

            // Count used vertex for current face
            int totalNumberOfPoints = 0;

            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop;
                _PolyhedralBoundedSolidHalfEdge he;
                _PolyhedralBoundedSolidHalfEdge heStart;
                loop = face.getBoundariesList().get(j);
                he = loop.getBoundaryStartHalfEdge();
                if ( he == null ) {
                    continue;
                }
                heStart = he;
                do {
                    // Logic
                    he = he.next();
                    if ( he == null  ) {
                        // Loop is not closed!
                        break;
                    }
                    // Counting
                    totalNumberOfPoints++;
                } while( he != heStart );
            }

            tessellateFace(gl, face, totalNumberOfPoints);
        }
    }
}
