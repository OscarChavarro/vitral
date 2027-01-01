package vsdk.toolkit.environment.geometry.geometricProcessing;

import java.util.HashSet;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.Curve;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.Md2Mesh;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurfaceGrid;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import vsdk.toolkit.processing.BezierPatchTessellator;

/**
Exports the curves and surfaces to 3D lines (`Calligraphic3DBuffer`), the
generic representation used to draw them without a 3D graphics API (i.e. as
the "free lines" of the hidden line algorithm of `HiddenLineRenderer`, or as
a plain wireframe).

Curves give their own line approximation. Surfaces are first exported to a
mesh, and the lines are the edges of the mesh, each one once (an edge shared
by two faces is not repeated). Surfaces sampled on a grid of their
parameters are exported to meshes of quadrilaterals, so their lines are the
lines of the grid, without the diagonals of a triangulation. The ones of a
NURBS surface are also the lines of its grid (see `NurbsSurfaceGrid`).

An infinite plane has no finite mesh: a finite square of it is exported as a
hint of its position (see `exportToCalligraphic3DBuffer(InfinitePlane,
Vector3Dd)`). A MD2 model is not a geometry: one of its key frames is
exported (see `exportToCalligraphic3DBuffer(Md2Mesh, int)`).

The volumes are not exported here: their lines are the edges of their
boundary representation (see `Volume.exportToPolyhedralBoundedSolid`).
*/
public class GeometryCalligraphicExporter
{
    /// Steps along u and v of the mesh of a subdivided Bezier patch, as in
    /// its OpenGL presentation
    public static final int BEZIER_PATCH_STEPS = 24;
    /// Side of the square shown of an infinite plane, as in its OpenGL
    /// presentation
    public static final double INFINITE_PLANE_SIZE = 20.0;
    /// Cells along each side of the square shown of an infinite plane
    public static final int INFINITE_PLANE_TILES = 10;

    private GeometryCalligraphicExporter()
    {
    }

    /**
    @param geometryRef a curve or a surface
    @return the lines of the geometry, in its own coordinates, or null if it
    is not a curve, nor a surface that can be exported to a mesh
    */
    /// BORROW: `geometryRef`: valid during the call.
    /// OWN (return): new buffer, null for a kind without lines; the caller holds it.
    public static Calligraphic3DBuffer exportToCalligraphic3DBuffer(Geometry geometryRef)
    {
        if ( geometryRef == null ) {
            return null;
        }
        /// BORROW: `curveRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Curve curveRef ) {
            return curveRef.exportToCalligraphic3DBuffer();
        }
        /// BORROW: `patchRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof ParametricBiCubicPatch patchRef ) {
            return exportEdges(patchRef.exportToQuadMesh());
        }
        /// BORROW: `surfaceRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof FunctionalExplicitSurface surfaceRef ) {
            /// OWN: used only in this method; released at its end.
            QuadMesh mesh = surfaceRef.exportToQuadMesh();
            return mesh != null ? exportEdges(mesh) : null;
        }
        /// BORROW: `patchRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof SubdividedBezierPatch patchRef ) {
            /// OWN: used only in this method; released at its end.
            QuadMesh mesh = BezierPatchTessellator.tessellateQuads(patchRef,
                BEZIER_PATCH_STEPS, BEZIER_PATCH_STEPS);
            return mesh != null ? exportEdges(mesh) : null;
        }
        /// BORROW: `surfaceRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof NurbsSurface surfaceRef ) {
            return exportGridLines(new NurbsSurfaceGrid(surfaceRef));
        }
        /// BORROW: `planeRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof InfinitePlane planeRef ) {
            return exportToCalligraphic3DBuffer(planeRef, new Vector3Dd(0, 0, 0));
        }
        /// BORROW: `meshRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof QuadMesh meshRef ) {
            return exportEdges(meshRef);
        }
        /// BORROW: `stripsRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleStripMesh stripsRef ) {
            /// OWN: used only in this method; released at its end.
            TriangleMesh mesh = stripsRef.exportToTriangleMesh();
            return mesh != null ? exportEdges(mesh) : null;
        }

        TriangleMeshGroup meshes = GeometryTriangulator.exportToTriangleMeshGroup(geometryRef);
        if ( meshes == null ) {
            return null;
        }
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();
        for ( TriangleMesh mesh : meshes.getMeshes() ) {
            addEdges(lines, mesh.getVertexPositions(), mesh.getTriangleIndexes(),
                mesh.getNumTriangles(), 3);
        }
        return lines;
    }

    /**
    @param plane
    @param near point of interest, in the coordinates of the plane (i.e. the
    point viewed by the camera), near which the square shown is centered
    @return the lines of a square of side `INFINITE_PLANE_SIZE` of the plane,
    divided into `INFINITE_PLANE_TILES` x `INFINITE_PLANE_TILES` cells (see
    `InfinitePlane.exportToQuadMesh`), or null for a degenerated plane
    */
    /// OWN (return): new buffer; the caller holds it.
    public static Calligraphic3DBuffer exportToCalligraphic3DBuffer(
        InfinitePlane plane, Vector3Dd near)
    {
        /// OWN: used only in this method; released at its end.
        QuadMesh mesh = plane.exportToQuadMesh(near, INFINITE_PLANE_SIZE,
            INFINITE_PLANE_TILES);
        return mesh != null ? exportEdges(mesh) : null;
    }

    /**
    @param model
    @param frame index of a key frame of the model
    @return the edges of the triangles of the frame (see
    `Md2Mesh.exportToTriangleMesh`), or null if the model has no such frame
    */
    /// OWN (return): new buffer; the caller holds it.
    public static Calligraphic3DBuffer exportToCalligraphic3DBuffer(
        Md2Mesh model, int frame)
    {
        /// OWN: used only in this method; released at its end.
        TriangleMesh mesh = model.exportToTriangleMesh(frame);
        return mesh != null ? exportEdges(mesh) : null;
    }

    /**
    @param mesh
    @return the edges of the quadrilaterals of the mesh, each one once
    */
    /// OWN (return): new object; the caller holds it.
    public static Calligraphic3DBuffer exportEdges(QuadMesh mesh)
    {
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();

        addEdges(lines, mesh.getVertexPositions(), mesh.getQuadIndices(),
            mesh.getNumQuads(), 4);
        return lines;
    }

    /**
    @param mesh
    @return the edges of the triangles of the mesh, each one once
    */
    /// OWN (return): new object; the caller holds it.
    public static Calligraphic3DBuffer exportEdges(TriangleMesh mesh)
    {
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();

        addEdges(lines, mesh.getVertexPositions(), mesh.getTriangleIndexes(),
            mesh.getNumTriangles(), 3);
        return lines;
    }

    /// OWN (return): new object; the caller holds it.
    private static Calligraphic3DBuffer exportGridLines(NurbsSurfaceGrid grid)
    {
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();

        for ( int i = 0; i < grid.getUCount(); i++ ) {
            for ( int j = 0; j < grid.getVCount(); j++ ) {
                if ( i + 1 < grid.getUCount() ) {
                    lines.add3DLine(grid.getPoint(i, j), grid.getPoint(i + 1, j));
                }
                if ( j + 1 < grid.getVCount() ) {
                    lines.add3DLine(grid.getPoint(i, j), grid.getPoint(i, j + 1));
                }
            }
        }
        return lines;
    }

    /**
    Adds the edges of the faces of a mesh, skipping the ones already added
    (by the vertex indexes of their ends, in any order).
    @param linesRef buffer receiving the edges
    @param positions x, y, z of each vertex
    @param faces indexes of the vertices of each face, `sides` per face
    @param numFaces number of faces
    @param sides number of vertices of each face
    */
    /// BORROW: `linesRef`: valid during the call.
    private static void addEdges(Calligraphic3DBuffer linesRef, double[] positions,
                                 int[] faces, int numFaces, int sides)
    {
        if ( positions == null || faces == null ) {
            return;
        }
        long numVertices = positions.length / 3;
        HashSet<Long> added = new HashSet<Long>();
        int f;
        int k;

        for ( f = 0; f < numFaces && sides*f + sides <= faces.length; f++ ) {
            for ( k = 0; k < sides; k++ ) {
                int a = faces[sides*f + k];
                int b = faces[sides*f + (k + 1) % sides];
                if ( a == b || a < 0 || b < 0 || a >= numVertices ||
                     b >= numVertices ) {
                    continue;
                }
                long key = Math.min(a, b) * numVertices + Math.max(a, b);
                if ( !added.add(key) ) {
                    continue;
                }
                linesRef.add3DLine(positions[3*a], positions[3*a + 1],
                    positions[3*a + 2], positions[3*b], positions[3*b + 1],
                    positions[3*b + 2]);
            }
        }
    }
}
