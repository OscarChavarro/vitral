package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;
import java.util.Arrays;

// VSDK classes
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.surface.FunctionalExplicitSurface;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.ParametricBiCubicPatch;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.SubdividedBezierPatch;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurfaceGrid;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.geometry.volume.BlobComponent;
import vsdk.toolkit.environment.geometry.volume.BlobSolid;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.HeightFieldSolid;
import vsdk.toolkit.environment.geometry.volume.ImplicitSolid;
import vsdk.toolkit.environment.geometry.volume.PolynomialSurface;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.QuadricSurface;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.geometry.volume.VoxelVolume;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.processing.BezierPatchTessellator;
import vsdk.toolkit.processing.SolidBoundaryTessellationReport;
import vsdk.toolkit.processing.SolidBoundaryTessellator;

/**
Tessellation of the geometries drawn as triangle meshes, shared by every
adapter that caches GPU meshes (the mesh based renderers of `jogl2`,
`jogl4`, `opengl1`, `opengl4` and `webgl`):

- `meshKey` gives a string that identifies the mesh of a geometry (equal
  keys give equal meshes), so the adapters keep one GPU mesh per key.
- `tessellate` gives the triangle arrays of the geometry (see
  `TriangleArrayBuilder`), which the adapters only upload.

Both dispatch on the class of the geometry to the methods of each kind
(`coneMeshKey`/`tessellateCone`...), and give null for the geometries that
are not tessellated here. The solids with no parametric tessellation
(quadrics, implicit solids and height fields) are tessellated by
`SolidBoundaryTessellator` within their finite bounds (the unbounded ones
clipped by the cube of `ImplicitSolid.DEFAULT_CLIPPING_HALF_SIZE`).
*/
public final class GeometryTessellator
{
    /// Divisions around the axis of cones, tubes and arrows
    public static final int SLICES = 32;
    /// Divisions along the major circle of a torus
    public static final int TORUS_MAJOR_SEGMENTS = 48;
    /// Divisions along the minor circle of a torus
    public static final int TORUS_MINOR_SEGMENTS = 24;
    /// Steps along each parameter of a subdivided Bezier patch
    public static final int BEZIER_TESSELLATION_STEPS = 24;
    /// Cells along the longest side of the bounds of a tessellated solid
    public static final int SOLID_BOUNDARY_RESOLUTION = 64;
    /// Side of the square shown for an infinite plane
    public static final double INFINITE_PLANE_SIZE = 20.0;
    /// Tiles along each side of the square shown for an infinite plane
    public static final int INFINITE_PLANE_TILES = 10;

    private GeometryTessellator()
    {
    }

    //= Dispatch ===========================================================

    /**
    @param geometryRef a geometry
    @return a string that identifies its mesh, or null if it is not
    tessellated here
    */
    /// BORROW: `geometryRef`: valid during the call.
    public static String meshKey(Geometry geometryRef)
    {
        /// BORROW: `cRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Cone cRef ) {
            return coneMeshKey(cRef);
        }
        /// BORROW: `aRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Arrow aRef ) {
            return arrowMeshKey(aRef);
        }
        /// BORROW: `bRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Box bRef ) {
            return boxMeshKey(bRef);
        }
        /// BORROW: `tRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Torus tRef ) {
            return torusMeshKey(tRef);
        }
        /// BORROW: `tRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Tube tRef ) {
            return tubeMeshKey(tRef);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Prism pRef ) {
            return prismMeshKey(pRef);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleMesh mRef ) {
            return triangleMeshMeshKey(mRef);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof QuadMesh mRef ) {
            return quadMeshMeshKey(mRef);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleStripMesh mRef ) {
            return triangleStripMeshMeshKey(mRef);
        }
        /// BORROW: `fRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof FunctionalExplicitSurface fRef ) {
            return functionalExplicitSurfaceMeshKey(fRef);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof ParametricBiCubicPatch pRef ) {
            return parametricBiCubicPatchMeshKey(pRef);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof SubdividedBezierPatch pRef ) {
            return subdividedBezierPatchMeshKey(pRef);
        }
        /// BORROW: `nRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof NurbsSurface nRef ) {
            return nurbsSurfaceMeshKey(nRef);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof InfinitePlane pRef ) {
            return infinitePlaneMeshKey(pRef);
        }
        /// BORROW: `vRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof VoxelVolume vRef ) {
            return voxelVolumeMeshKey(vRef);
        }
        /// BORROW: `qRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof QuadricSurface qRef ) {
            return quadricSurfaceMeshKey(qRef);
        }
        /// BORROW: `sRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof ImplicitSolid sRef ) {
            return implicitSolidMeshKey(sRef);
        }
        /// BORROW: `hRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof HeightFieldSolid hRef ) {
            return heightFieldSolidMeshKey(hRef);
        }
        return null;
    }

    /**
    @param geometryRef a geometry
    @param withTangentFrames true to build the tangents and binormals
    @return its triangle arrays, or null if it is not tessellated here or it
    can not be tessellated
    */
    /// BORROW: `geometryRef`: the geometry of the caller; only read during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellate(
        Geometry geometryRef, boolean withTangentFrames)
    {
        /// BORROW: `cRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Cone cRef ) {
            return tessellateCone(cRef, withTangentFrames);
        }
        /// BORROW: `aRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Arrow aRef ) {
            return tessellateArrow(aRef, SLICES, withTangentFrames);
        }
        /// BORROW: `bRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Box bRef ) {
            return tessellateBox(bRef, withTangentFrames);
        }
        /// BORROW: `tRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Torus tRef ) {
            return tessellateTorus(tRef, TORUS_MAJOR_SEGMENTS,
                TORUS_MINOR_SEGMENTS, withTangentFrames);
        }
        /// BORROW: `tRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Tube tRef ) {
            return tessellateTube(tRef, withTangentFrames);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof Prism pRef ) {
            return tessellatePrism(pRef, withTangentFrames);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleMesh mRef ) {
            return tessellateTriangleMesh(mRef, mRef.isDoubleSided(),
                withTangentFrames);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof QuadMesh mRef ) {
            return tessellateQuadMesh(mRef, withTangentFrames);
        }
        /// BORROW: `mRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof TriangleStripMesh mRef ) {
            return tessellateTriangleStripMesh(mRef, withTangentFrames);
        }
        /// BORROW: `fRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof FunctionalExplicitSurface fRef ) {
            return tessellateFunctionalExplicitSurface(fRef, withTangentFrames);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof ParametricBiCubicPatch pRef ) {
            return tessellateParametricBiCubicPatch(pRef, withTangentFrames);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof SubdividedBezierPatch pRef ) {
            return tessellateSubdividedBezierPatch(pRef, withTangentFrames);
        }
        /// BORROW: `nRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof NurbsSurface nRef ) {
            return tessellateNurbsSurface(nRef, withTangentFrames);
        }
        /// BORROW: `pRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof InfinitePlane pRef ) {
            return tessellateInfinitePlane(pRef, withTangentFrames);
        }
        /// BORROW: `vRef`: parameter `geometryRef`; valid in this method.
        if ( geometryRef instanceof VoxelVolume vRef ) {
            return tessellateVoxelVolume(vRef, withTangentFrames);
        }
        if ( geometryRef instanceof QuadricSurface || geometryRef instanceof ImplicitSolid ||
             geometryRef instanceof HeightFieldSolid ) {
            return tessellateSolidBoundary(geometryRef, withTangentFrames);
        }
        return null;
    }

    /** Exact text of the coordinates, as `Vector3Dd.toString` rounds them */
    private static String keyOf(Vector3Dd v)
    {
        return v.x() + "," + v.y() + "," + v.z();
    }

    //= Volumes ============================================================

    /// BORROW: `coneRef`: valid during the call.
    public static String coneMeshKey(Cone coneRef)
    {
        return "cone/" + coneRef.getBottomRadius() + "/" + coneRef.getTopRadius() +
            "/" + coneRef.getHeight();
    }

    /**
    @return the side and the caps of the cone (the top one if its radius is
    not zero), `SLICES` divisions around its axis
    */
    /// BORROW: `coneRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateCone(
        Cone coneRef, boolean withTangentFrames)
    {
        double r1 = coneRef.getBottomRadius();
        double r2 = coneRef.getTopRadius();
        double h = coneRef.getHeight();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            Math.max(Math.max(r1, r2), h), withTangentFrames);

        builder.addFrustum(0, r1, h, r2, SLICES);
        builder.addDisk(0, 0, r1, false, SLICES);
        if ( r2 > 0.0 ) {
            builder.addDisk(h, 0, r2, true, SLICES);
        }
        return builder.buildArrays();
    }

    /// BORROW: `arrowRef`: valid during the call.
    public static String arrowMeshKey(Arrow arrowRef)
    {
        return "arrow/" + arrowRef.getBaseLength() + "/" + arrowRef.getHeadLength() +
            "/" + arrowRef.getBaseRadius() + "/" + arrowRef.getHeadRadius();
    }

    /**
    @param slices divisions around the axis (`SLICES` for the meshes of
    `tessellate`, fewer for the arrows of the gizmos)
    @return the base cylinder (side and bottom cap) and the head cone (side
    and the ring under it) of the arrow
    */
    /// BORROW: `arrowRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateArrow(
        Arrow arrowRef, int slices, boolean withTangentFrames)
    {
        double h1 = arrowRef.getBaseLength();
        double h2 = arrowRef.getHeadLength();
        double r1 = arrowRef.getBaseRadius();
        double r2 = arrowRef.getHeadRadius();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(h1 + h2,
            withTangentFrames);

        builder.addFrustum(0, r1, h1, r1, slices);
        builder.addDisk(0, 0, r1, false, slices);
        builder.addFrustum(h1, r2, h1 + h2, 0, slices);
        builder.addDisk(h1, r1, r2, false, slices);
        return builder.buildArrays();
    }

    /// BORROW: `boxRef`: valid during the call.
    public static String boxMeshKey(Box boxRef)
    {
        /// BORROW: result of `Box.getRawBounds`; valid in this method.
        Vector3Dd[] boundsRef = boxRef.getRawBounds();
        return "box/" + boundsRef[0].x() + "/" + boundsRef[0].y() + "/" +
            boundsRef[0].z() + "/" + boundsRef[1].x() + "/" + boundsRef[1].y() + "/" +
            boundsRef[1].z();
    }

    /**
    @return the six faces of the box
    */
    /// BORROW: `boxRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateBox(
        Box boxRef, boolean withTangentFrames)
    {
        Vector3Dd size = boxRef.getSize();
        /// BORROW: result of `Box.getRawBounds`; valid in this method.
        Vector3Dd[] boundsRef = boxRef.getRawBounds();
        double x0 = boundsRef[0].x(), y0 = boundsRef[0].y(), z0 = boundsRef[0].z();
        double x1 = boundsRef[1].x(), y1 = boundsRef[1].y(), z1 = boundsRef[1].z();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            Math.max(size.x(), Math.max(size.y(), size.z())), withTangentFrames);

        // Each face is given counterclockwise seen from outside
        addBoxFace(builder, new Vector3Dd(0, 0, -1),
            new Vector3Dd(x0, y0, z0), new Vector3Dd(x0, y1, z0),
            new Vector3Dd(x1, y1, z0), new Vector3Dd(x1, y0, z0));
        addBoxFace(builder, new Vector3Dd(0, 0, 1),
            new Vector3Dd(x0, y0, z1), new Vector3Dd(x1, y0, z1),
            new Vector3Dd(x1, y1, z1), new Vector3Dd(x0, y1, z1));
        addBoxFace(builder, new Vector3Dd(0, -1, 0),
            new Vector3Dd(x0, y0, z1), new Vector3Dd(x0, y0, z0),
            new Vector3Dd(x1, y0, z0), new Vector3Dd(x1, y0, z1));
        addBoxFace(builder, new Vector3Dd(-1, 0, 0),
            new Vector3Dd(x0, y1, z1), new Vector3Dd(x0, y1, z0),
            new Vector3Dd(x0, y0, z0), new Vector3Dd(x0, y0, z1));
        addBoxFace(builder, new Vector3Dd(0, 1, 0),
            new Vector3Dd(x1, y1, z1), new Vector3Dd(x1, y1, z0),
            new Vector3Dd(x0, y1, z0), new Vector3Dd(x0, y1, z1));
        addBoxFace(builder, new Vector3Dd(1, 0, 0),
            new Vector3Dd(x1, y0, z1), new Vector3Dd(x1, y0, z0),
            new Vector3Dd(x1, y1, z0), new Vector3Dd(x1, y1, z1));
        return builder.buildArrays();
    }

    /**
    Adds a face whose vertices are given in the order upper left, lower left,
    lower right, upper right as seen from outside (the Jogl2 texture layout),
    and which is wound so its front side looks outside.
    */
    private static void addBoxFace(TriangleArrayBuilder builder, Vector3Dd n,
                                   Vector3Dd a, Vector3Dd b, Vector3Dd c,
                                   Vector3Dd d)
    {
        Vector3Dd winding = b.subtract(a).crossProduct(c.subtract(b));

        if ( winding.dotProduct(n) >= 0 ) {
            builder.addQuad(a, n, 0, 1, b, n, 0, 0, c, n, 1, 0, d, n, 1, 1);
        }
        else {
            builder.addQuad(d, n, 1, 1, c, n, 1, 0, b, n, 0, 0, a, n, 0, 1);
        }
    }

    /// BORROW: `torusRef`: valid during the call.
    public static String torusMeshKey(Torus torusRef)
    {
        return "torus/" + torusRef.getMajorRadius() + "/" + torusRef.getMinorRadius();
    }

    /**
    @param majorSegments divisions along the major circle
    (`TORUS_MAJOR_SEGMENTS` for the meshes of `tessellate`)
    @param minorSegments divisions along the minor circle
    (`TORUS_MINOR_SEGMENTS` for the meshes of `tessellate`)
    @return the surface of the torus, majorSegments x minorSegments quads
    */
    /// BORROW: `torusRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateTorus(
        Torus torusRef, int majorSegments, int minorSegments,
        boolean withTangentFrames)
    {
        double bigR = torusRef.getMajorRadius();
        double smallR = torusRef.getMinorRadius();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(bigR + smallR,
            withTangentFrames);
        int nw = majorSegments;
        int nv = minorSegments;

        for ( int i = 0; i < nw; i++ ) {
            double w0 = 2 * Math.PI * i / nw;
            double w1 = 2 * Math.PI * (i + 1) / nw;

            for ( int j = 0; j < nv; j++ ) {
                double v0 = 2 * Math.PI * j / nv;
                double v1 = 2 * Math.PI * (j + 1) / nv;

                builder.addQuad(
                    torusPoint(bigR, smallR, w0, v0), torusNormal(w0, v0),
                    (double)i / nw, (double)j / nv,
                    torusPoint(bigR, smallR, w1, v0), torusNormal(w1, v0),
                    (double)(i + 1) / nw, (double)j / nv,
                    torusPoint(bigR, smallR, w1, v1), torusNormal(w1, v1),
                    (double)(i + 1) / nw, (double)(j + 1) / nv,
                    torusPoint(bigR, smallR, w0, v1), torusNormal(w0, v1),
                    (double)i / nw, (double)(j + 1) / nv);
            }
        }
        return builder.buildArrays();
    }

    /**
    @param bigR major radius
    @param smallR minor radius
    @param w angle along the major circle
    @param v angle along the minor circle
    @return the point of the torus at those angles
    */
    public static Vector3Dd torusPoint(double bigR, double smallR, double w,
                                       double v)
    {
        return new Vector3Dd(
            (bigR + smallR * Math.cos(v)) * Math.cos(w),
            (bigR + smallR * Math.cos(v)) * Math.sin(w),
            smallR * Math.sin(v));
    }

    /**
    @return the unit normal of the torus at the angles w and v
    */
    public static Vector3Dd torusNormal(double w, double v)
    {
        return new Vector3Dd(Math.cos(v) * Math.cos(w),
            Math.cos(v) * Math.sin(w), Math.sin(v));
    }

    /// BORROW: `tubeRef`: valid during the call.
    public static String tubeMeshKey(Tube tubeRef)
    {
        return "tube/" + tubeRef.getInternalRadius() + "/" +
            tubeRef.getExternalRadius() + "/" + tubeRef.getHeight();
    }

    /**
    @return the walls and caps of the tube (a ring visible from both sides,
    if it is a washer)
    */
    /// BORROW: `tubeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateTube(
        Tube tubeRef, boolean withTangentFrames)
    {
        double ri = tubeRef.getInternalRadius();
        double re = tubeRef.getExternalRadius();
        double h = tubeRef.getHeight();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            Math.max(re, h), withTangentFrames);

        if ( tubeRef.isWasher() ) {
            builder.addDisk(0, ri, re, true, SLICES);
            builder.setDoubleSided(true);
            return builder.buildArrays();
        }
        builder.addFrustum(0, re, h, re, SLICES);
        if ( ri > 0.0 ) {
            addTubeInternalWall(builder, ri, h);
        }
        builder.addDisk(0, ri, re, false, SLICES);
        builder.addDisk(h, ri, re, true, SLICES);
        return builder.buildArrays();
    }

    /**
    The internal wall faces the axis: its quads go clockwise seen from
    outside the hole, with normals pointing to the axis.
    */
    private static void addTubeInternalWall(TriangleArrayBuilder builder,
                                            double r, double h)
    {
        for ( int i = 0; i < SLICES; i++ ) {
            double a0 = 2 * Math.PI * i / SLICES;
            double a1 = 2 * Math.PI * (i + 1) / SLICES;
            double c0 = Math.cos(a0);
            double s0 = Math.sin(a0);
            double c1 = Math.cos(a1);
            double s1 = Math.sin(a1);
            Vector3Dd n0 = new Vector3Dd(-c0, -s0, 0);
            Vector3Dd n1 = new Vector3Dd(-c1, -s1, 0);
            double u0 = (double)i / SLICES;
            double u1 = (double)(i + 1) / SLICES;

            builder.addQuad(
                new Vector3Dd(r * c1, r * s1, 0), n1, u1, 0,
                new Vector3Dd(r * c0, r * s0, 0), n0, u0, 0,
                new Vector3Dd(r * c0, r * s0, h), n0, u0, 1,
                new Vector3Dd(r * c1, r * s1, h), n1, u1, 1);
        }
    }

    /// BORROW: `prismRef`: valid during the call.
    public static String prismMeshKey(Prism prismRef)
    {
        ArrayList<Vector2Dd> base = prismRef.getBase();
        StringBuilder key = new StringBuilder();
        key.append("prism/").append(prismRef.getHeight()).append('/')
            .append(base.size());
        for ( int i = 0; i < base.size(); i++ ) {
            key.append('/').append(base.get(i).x()).append('/')
                .append(base.get(i).y());
        }
        return key.toString();
    }

    /**
    @return the walls and the caps of the prism, or null if it has no valid
    parameters
    */
    /// BORROW: `prismRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellatePrism(
        Prism prismRef, boolean withTangentFrames)
    {
        ArrayList<Integer> triangles = new ArrayList<Integer>();
        if ( !prismRef.hasValidParameters() || prismRef.triangulateBase(triangles) <= 0 ) {
            return null;
        }
        ArrayList<Vector2Dd> base = prismRef.getBase();
        int n = base.size();
        double h = prismRef.getHeight();
        double r = prismRef.getCircumradius();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            Math.max(2 * r, h), withTangentFrames);

        // Texture coordinates as `Prism.doExtraInformation`: the caps are
        // mapped from the box of the base, the walls around the perimeter
        double minX = base.get(0).x();
        double minY = base.get(0).y();
        double maxX = minX;
        double maxY = minY;
        for ( int i = 1; i < n; i++ ) {
            minX = Math.min(minX, base.get(i).x());
            minY = Math.min(minY, base.get(i).y());
            maxX = Math.max(maxX, base.get(i).x());
            maxY = Math.max(maxY, base.get(i).y());
        }
        double width = maxX - minX;
        double depth = maxY - minY;

        //- Walls: the base is counterclockwise, the exterior on the right -
        for ( int i = 0; i < n; i++ ) {
            Vector2Dd a = base.get(i);
            Vector2Dd b = base.get((i + 1) % n);
            double ex = b.x() - a.x();
            double ey = b.y() - a.y();
            double length = Math.sqrt(ex * ex + ey * ey);
            Vector3Dd normal = new Vector3Dd(ey / length, -ex / length, 0);
            double u0 = ((double)i) / ((double)n);
            double u1 = ((double)(i + 1)) / ((double)n);
            builder.addQuad(
                new Vector3Dd(a.x(), a.y(), 0), normal, u0, 0,
                new Vector3Dd(b.x(), b.y(), 0), normal, u1, 0,
                new Vector3Dd(b.x(), b.y(), h), normal, u1, 1,
                new Vector3Dd(a.x(), a.y(), h), normal, u0, 1);
        }

        //- Caps -----------------------------------------------------------
        Vector3Dd up = new Vector3Dd(0, 0, 1);
        Vector3Dd down = new Vector3Dd(0, 0, -1);
        for ( int i = 0; i < triangles.size(); i += 3 ) {
            Vector2Dd a = base.get(triangles.get(i));
            Vector2Dd b = base.get(triangles.get(i + 1));
            Vector2Dd c = base.get(triangles.get(i + 2));
            double ua = (a.x() - minX) / width;
            double va = (a.y() - minY) / depth;
            double ub = (b.x() - minX) / width;
            double vb = (b.y() - minY) / depth;
            double uc = (c.x() - minX) / width;
            double vc = (c.y() - minY) / depth;
            builder.addTriangle(
                new Vector3Dd(a.x(), a.y(), h), up, ua, va,
                new Vector3Dd(b.x(), b.y(), h), up, ub, vb,
                new Vector3Dd(c.x(), c.y(), h), up, uc, vc);
            builder.addTriangle(
                new Vector3Dd(a.x(), a.y(), 0), down, ua, va,
                new Vector3Dd(c.x(), c.y(), 0), down, uc, vc,
                new Vector3Dd(b.x(), b.y(), 0), down, ub, vb);
        }
        return builder.buildArrays();
    }

    /// BORROW: `volumeRef`: valid during the call.
    public static String voxelVolumeMeshKey(VoxelVolume volumeRef)
    {
        return "voxelvolume/" + System.identityHashCode(volumeRef) + "/" +
            volumeRef.getThreshold();
    }

    /**
    @return the boundary faces of the filled voxels (the volume fills the
    cube from -1 to 1), or null if no voxel is filled
    */
    /// BORROW: `volumeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateVoxelVolume(
        VoxelVolume volumeRef, boolean withTangentFrames)
    {
        int[] size = { volumeRef.getXSize(), volumeRef.getYSize(), volumeRef.getZSize() };
        double[] step = { 2.0 / size[0], 2.0 / size[1], 2.0 / size[2] };
        TriangleArrayBuilder builder = new TriangleArrayBuilder(2.0,
            withTangentFrames);
        int faceCount = 0;

        for ( int z = 0; z < size[2]; z++ ) {
            for ( int y = 0; y < size[1]; y++ ) {
                for ( int x = 0; x < size[0]; x++ ) {
                    if ( !volumeRef.isFilled(x, y, z) ) {
                        continue;
                    }
                    int[] cell = { x, y, z };
                    for ( int axis = 0; axis < 3; axis++ ) {
                        for ( int side = -1; side <= 1; side += 2 ) {
                            int[] neighbor = { x, y, z };
                            neighbor[axis] += side;
                            if ( !volumeRef.isFilled(neighbor[0], neighbor[1],
                                     neighbor[2]) ) {
                                addVoxelFace(builder, cell, step, axis,
                                    side > 0);
                                faceCount++;
                            }
                        }
                    }
                }
            }
        }
        if ( faceCount == 0 ) {
            return null;
        }
        return builder.buildArrays();
    }

    /**
    Adds the face of a voxel perpendicular to an axis (0: x, 1: y, 2: z),
    on its positive side or not, counterclockwise seen from outside.
    */
    /// BORROW: `cellRef`, `stepRef`: valid during the call.
    private static void addVoxelFace(TriangleArrayBuilder builder, int[] cellRef,
                                     double[] stepRef, int axis, boolean positive)
    {
        // The other two axes, in cyclic order, so u x v points along +axis
        int uAxis = (axis + 1) % 3;
        int vAxis = (axis + 2) % 3;
        double[] base = new double[3];
        double[] u = new double[3];
        double[] v = new double[3];
        double[] n = new double[3];

        for ( int i = 0; i < 3; i++ ) {
            base[i] = cellRef[i] * stepRef[i] - 1;
        }
        if ( positive ) {
            base[axis] += stepRef[axis];
        }
        u[uAxis] = stepRef[uAxis];
        v[vAxis] = stepRef[vAxis];
        n[axis] = positive ? 1 : -1;

        Vector3Dd p0 = new Vector3Dd(base[0], base[1], base[2]);
        Vector3Dd p1 = new Vector3Dd(base[0] + u[0], base[1] + u[1], base[2] + u[2]);
        Vector3Dd p2 = new Vector3Dd(base[0] + u[0] + v[0], base[1] + u[1] + v[1],
            base[2] + u[2] + v[2]);
        Vector3Dd p3 = new Vector3Dd(base[0] + v[0], base[1] + v[1], base[2] + v[2]);
        Vector3Dd normal = new Vector3Dd(n[0], n[1], n[2]);

        if ( positive ) {
            builder.addQuad(p0, normal, 0, 0, p1, normal, 1, 0,
                p2, normal, 1, 1, p3, normal, 0, 1);
        }
        else {
            builder.addQuad(p0, normal, 0, 0, p3, normal, 0, 1,
                p2, normal, 1, 1, p1, normal, 1, 0);
        }
    }

    /// BORROW: `quadricRef`: valid during the call.
    public static String quadricSurfaceMeshKey(QuadricSurface quadricRef)
    {
        return "quadric/" + keyOf(quadricRef.squareCoefficients()) + "/" +
            keyOf(quadricRef.mixedCoefficients()) + "/" +
            keyOf(quadricRef.linearCoefficients()) + "/" +
            quadricRef.constantCoefficient() + "/" + SOLID_BOUNDARY_RESOLUTION;
    }

    /// BORROW: `solidRef`: valid during the call.
    public static String implicitSolidMeshKey(ImplicitSolid solidRef)
    {
        /// BORROW: `bRef`: parameter `solidRef`; valid in this method.
        if ( solidRef instanceof BlobSolid bRef ) {
            StringBuilder key = new StringBuilder("blob/");
            key.append(bRef.getThreshold());
            for ( long i = 0; i < bRef.getComponentCount(); i++ ) {
                BlobComponent c = bRef.getComponent(i);
                key.append('/').append(keyOf(c.getCenter())).append('/')
                    .append(c.getRadius()).append('/').append(c.getStrength());
            }
            return key.append('/').append(SOLID_BOUNDARY_RESOLUTION).toString();
        }
        /// BORROW: `pRef`: parameter `solidRef`; valid in this method.
        if ( solidRef instanceof PolynomialSurface pRef ) {
            return "polynomial/" + pRef.getOrder() + "/" +
                Arrays.toString(pRef.getCoefficients()) + "/" +
                SOLID_BOUNDARY_RESOLUTION;
        }
        return "tessellatedsolid/" + System.identityHashCode(solidRef) + "/" +
            SOLID_BOUNDARY_RESOLUTION;
    }

    /// BORROW: `solidRef`: valid during the call.
    public static String heightFieldSolidMeshKey(HeightFieldSolid solidRef)
    {
        return "tessellatedsolid/" + System.identityHashCode(solidRef) + "/" +
            SOLID_BOUNDARY_RESOLUTION;
    }

    /**
    @param geometryRef solid with no parametric tessellation
    @return the boundary of the solid, built by `SolidBoundaryTessellator`
    with `SOLID_BOUNDARY_RESOLUTION` cells along the longest side of its
    bounds, or null if its bounds can not be determined or it is empty
    */
    /// BORROW: `geometryRef`: the geometry of the caller; only read during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateSolidBoundary(
        Geometry geometryRef, boolean withTangentFrames)
    {
        GeometryBounds bounds = new GeometryBounds();
        geometryRef.getBounds(bounds);
        if ( bounds.getKind() == GeometryBounds.Kind.Unbounded ) {
            double c = ImplicitSolid.DEFAULT_CLIPPING_HALF_SIZE;
            bounds.setFinite(new Vector3Dd(-c, -c, -c), new Vector3Dd(c, c, c));
        }
        if ( bounds.getKind() != GeometryBounds.Kind.Finite ) {
            return null;
        }
        SimpleBody body = new SimpleBody();
        // cpp setGeometryReference (borrowed); the same under garbage collection.
        body.setGeometry(geometryRef);
        SolidBoundaryTessellationReport report = new SolidBoundaryTessellationReport();
        double size = TriangleArrayBuilder.characteristicSize(new double[] {
            bounds.getMinimum().x(), bounds.getMinimum().y(),
            bounds.getMinimum().z(), bounds.getMaximum().x(),
            bounds.getMaximum().y(), bounds.getMaximum().z()});
        // The margin keeps the extreme points of the solid inside the region
        /// OWN: used only in this method; released at its end.
        TriangleMesh mesh = SolidBoundaryTessellator.tessellate(body,
            bounds.inflated(1e-3 * size), SOLID_BOUNDARY_RESOLUTION, report);
        if ( mesh == null ) {
            return null;
        }
        return tessellateTriangleMesh(mesh, mesh.isDoubleSided(),
            withTangentFrames);
    }

    //= Surfaces ===========================================================

    /// BORROW: `meshRef`: valid during the call.
    public static String triangleMeshMeshKey(TriangleMesh meshRef)
    {
        return "trianglemesh/" + System.identityHashCode(meshRef);
    }

    /**
    @param doubleSided true to make it visible from both sides
    @return a copy of the triangles of the mesh (normal +z where it has no
    normals, texture coordinates 0 where it has none), or null if it has no
    vertices or triangles
    */
    /// BORROW: `meshRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateTriangleMesh(
        TriangleMesh meshRef, boolean doubleSided, boolean withTangentFrames)
    {
        if ( meshRef.getVertexPositions() == null || meshRef.getVertexPositions().length == 0 ||
             meshRef.getTriangleIndexes() == null || meshRef.getTriangleIndexes().length == 0 ) {
            return null;
        }
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(meshRef.getMinMax()),
            withTangentFrames);
        double[] p = meshRef.getVertexPositions();
        double[] n = meshRef.getVertexNormals();
        double[] uv = meshRef.getVertexUvs();
        int[] idx = meshRef.getTriangleIndexes();

        builder.setDoubleSided(doubleSided);
        for ( int t = 0; t + 2 < idx.length; t += 3 ) {
            Vector3Dd[] pos = new Vector3Dd[3];
            Vector3Dd[] nor = new Vector3Dd[3];
            double[] u = new double[3];
            double[] v = new double[3];

            for ( int k = 0; k < 3; k++ ) {
                int i = idx[t + k];
                pos[k] = new Vector3Dd(p[3 * i], p[3 * i + 1], p[3 * i + 2]);
                nor[k] = (n != null && n.length >= 3 * i + 3)
                    ? new Vector3Dd(n[3 * i], n[3 * i + 1], n[3 * i + 2])
                    : new Vector3Dd(0, 0, 1);
                if ( uv != null && uv.length >= 2 * i + 2 ) {
                    u[k] = uv[2 * i];
                    v[k] = uv[2 * i + 1];
                }
            }
            builder.addTriangle(pos[0], nor[0], u[0], v[0], pos[1], nor[1],
                u[1], v[1], pos[2], nor[2], u[2], v[2]);
        }
        return builder.buildArrays();
    }

    /// BORROW: `meshRef`: valid during the call.
    public static String quadMeshMeshKey(QuadMesh meshRef)
    {
        return "quadmesh/" + System.identityHashCode(meshRef);
    }

    /**
    @return the quads of the mesh, visible from both sides (the normal of a
    quad, the cross product of its diagonals, where it has no normals), or
    null if it has no vertices or quads; quads with indexes out of range are
    skipped
    */
    /// BORROW: `meshRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateQuadMesh(
        QuadMesh meshRef, boolean withTangentFrames)
    {
        double[] p = meshRef.getVertexPositions();
        double[] n = meshRef.getVertexNormals();
        double[] uv = meshRef.getVertexUvs();
        int[] idx = meshRef.getQuadIndices();
        int numVertices = p != null ? p.length / 3 : 0;

        if ( p == null || idx == null || meshRef.getNumQuads() <= 0 ) {
            return null;
        }
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(meshRef.getMinMax()),
            withTangentFrames);
        builder.setDoubleSided(true);
        for ( int q = 0; q < meshRef.getNumQuads() && 4 * q + 3 < idx.length; q++ ) {
            Vector3Dd[] pos = new Vector3Dd[4];
            Vector3Dd[] nor = new Vector3Dd[4];
            double[] u = new double[4];
            double[] v = new double[4];
            boolean valid = true;

            for ( int k = 0; k < 4; k++ ) {
                int i = idx[4 * q + k];
                if ( i < 0 || i >= numVertices ) {
                    valid = false;
                    break;
                }
                pos[k] = new Vector3Dd(p[3 * i], p[3 * i + 1], p[3 * i + 2]);
                nor[k] = (n != null && n.length >= 3 * i + 3)
                    ? new Vector3Dd(n[3 * i], n[3 * i + 1], n[3 * i + 2])
                    : null;
                if ( uv != null && uv.length >= 2 * i + 2 ) {
                    u[k] = uv[2 * i];
                    v[k] = uv[2 * i + 1];
                }
            }
            if ( !valid ) {
                continue;
            }
            // Normal of the quad: cross product of its diagonals
            Vector3Dd face = pos[2].subtract(pos[0]).crossProduct(
                pos[3].subtract(pos[1]));
            if ( !(face.length() > 0) ) {
                face = new Vector3Dd(0, 0, 1);
            }
            for ( int k = 0; k < 4; k++ ) {
                if ( nor[k] == null || !(nor[k].length() > 0) ) {
                    nor[k] = face;
                }
            }
            builder.addQuad(pos[0], nor[0], u[0], v[0], pos[1], nor[1], u[1], v[1],
                pos[2], nor[2], u[2], v[2], pos[3], nor[3], u[3], v[3]);
        }
        return builder.buildArrays();
    }

    /// BORROW: `stripsRef`: valid during the call.
    public static String triangleStripMeshMeshKey(TriangleStripMesh stripsRef)
    {
        return "trianglestripmesh/" + System.identityHashCode(stripsRef);
    }

    /**
    @return the triangles of the strips, visible from both sides (the
    normal of a triangle where a vertex has no normal; degenerate triangles
    skipped), or null if it has no triangles
    */
    /// BORROW: `stripsRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateTriangleStripMesh(
        TriangleStripMesh stripsRef, boolean withTangentFrames)
    {
        /// OWN: used only in this method; released at its end.
        TriangleMesh mesh = stripsRef.exportToTriangleMesh();
        if ( mesh == null || mesh.getNumTriangles() <= 0 ) {
            return null;
        }
        double[] p = mesh.getVertexPositions();
        int[] idx = mesh.getTriangleIndexes();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(stripsRef.getMinMax()),
            withTangentFrames);
        builder.setDoubleSided(true);
        for ( int t = 0; t + 2 < idx.length; t += 3 ) {
            Vector3Dd[] pos = new Vector3Dd[3];
            Vector3Dd[] nor = new Vector3Dd[3];

            for ( int k = 0; k < 3; k++ ) {
                int i = idx[t + k];
                pos[k] = new Vector3Dd(p[3 * i], p[3 * i + 1], p[3 * i + 2]);
                nor[k] = stripsRef.getVertexAt(i).getNormal();
            }
            Vector3Dd face = pos[1].subtract(pos[0]).crossProduct(
                pos[2].subtract(pos[0]));
            if ( !(face.length() > 0) ) {
                continue;
            }
            for ( int k = 0; k < 3; k++ ) {
                if ( nor[k] == null || !(nor[k].length() > 0) ) {
                    nor[k] = face;
                }
            }
            builder.addTriangle(pos[0], nor[0], 0, 0, pos[1], nor[1], 0, 0,
                pos[2], nor[2], 0, 0);
        }
        return builder.buildArrays();
    }

    /// BORROW: `surfaceRef`: valid during the call.
    public static String functionalExplicitSurfaceMeshKey(
        FunctionalExplicitSurface surfaceRef)
    {
        return "functionalexplicitsurface/" + System.identityHashCode(surfaceRef) +
            "/" + System.identityHashCode(surfaceRef.getInternalTriangleMesh());
    }

    /**
    @return the triangles of the internal mesh of the surface, visible from
    both sides, with texture coordinates from its x and y bounds, or null if
    it has no valid tessellation (i.e. its function could not be evaluated)
    */
    /// BORROW: `surfaceRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays
    tessellateFunctionalExplicitSurface(FunctionalExplicitSurface surfaceRef,
                                        boolean withTangentFrames)
    {
        /// BORROW: result of `FunctionalExplicitSurface.getInternalTriangleMesh`; valid in this
        /// method.
        TriangleMesh meshRef = surfaceRef.getInternalTriangleMesh();

        if ( meshRef == null ) {
            return null;
        }
        double[] p = meshRef.getVertexPositions();
        double[] n = meshRef.getVertexNormals();
        int[] idx = meshRef.getTriangleIndexes();

        if ( p == null || idx == null || idx.length < 3 ) {
            return null;
        }
        double sizeX = surfaceRef.getMaxXBound() - surfaceRef.getMinXBound();
        double sizeY = surfaceRef.getMaxYBound() - surfaceRef.getMinYBound();
        double sizeZ = surfaceRef.getMaxZBound() - surfaceRef.getMinZBound();
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            Math.max(Math.abs(sizeX), Math.max(Math.abs(sizeY), Math.abs(sizeZ))),
            withTangentFrames);
        Vector3Dd[] pos = new Vector3Dd[3];
        Vector3Dd[] nor = new Vector3Dd[3];
        double[] u = new double[3];
        double[] v = new double[3];

        builder.setDoubleSided(true);
        for ( int t = 0; t + 2 < idx.length; t += 3 ) {
            for ( int k = 0; k < 3; k++ ) {
                int i = idx[t + k];

                pos[k] = new Vector3Dd(p[3 * i], p[3 * i + 1], p[3 * i + 2]);
                nor[k] = (n != null && n.length >= 3 * i + 3)
                    ? new Vector3Dd(n[3 * i], n[3 * i + 1], n[3 * i + 2])
                    : null;
                u[k] = sizeX != 0 ? (pos[k].x() - surfaceRef.getMinXBound()) / sizeX : 0;
                v[k] = sizeY != 0 ? (pos[k].y() - surfaceRef.getMinYBound()) / sizeY : 0;
            }
            Vector3Dd face = pos[1].subtract(pos[0]).crossProduct(pos[2].subtract(pos[0]));

            if ( face.length() < 1e-15 ) {
                continue;
            }
            for ( int k = 0; k < 3; k++ ) {
                if ( nor[k] == null || !(nor[k].length() > 1e-12) ) {
                    nor[k] = face;
                }
            }
            // The front side is the one the normals point to
            if ( nor[0].add(nor[1]).add(nor[2]).dotProduct(face) >= 0 ) {
                builder.addTriangle(pos[0], nor[0], u[0], v[0], pos[1], nor[1],
                    u[1], v[1], pos[2], nor[2], u[2], v[2]);
            }
            else {
                builder.addTriangle(pos[2], nor[2], u[2], v[2], pos[1], nor[1],
                    u[1], v[1], pos[0], nor[0], u[0], v[0]);
            }
        }
        return builder.buildArrays();
    }

    /// BORROW: `patchRef`: valid during the call.
    public static String parametricBiCubicPatchMeshKey(
        ParametricBiCubicPatch patchRef)
    {
        return "parametricbicubicpatch/" + System.identityHashCode(patchRef) + "/" +
            patchRef.getType() + "/" + patchRef.getApproximationSteps() + "/" +
            patchRef.getGeometryMatrixX().hashCode() + "/" +
            patchRef.getGeometryMatrixY().hashCode() + "/" +
            patchRef.getGeometryMatrixZ().hashCode();
    }

    /**
    @return the grid of `getApproximationSteps()` x `getApproximationSteps()`
    cells of the patch, visible from both sides
    */
    /// BORROW: `patchRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays
    tessellateParametricBiCubicPatch(ParametricBiCubicPatch patchRef,
                                     boolean withTangentFrames)
    {
        int steps = Math.max(1, patchRef.getApproximationSteps());
        int n = steps + 1;
        Vector3Dd[][] points = new Vector3Dd[n][n];
        Vector3Dd[][] normals = new Vector3Dd[n][n];

        for ( int i = 0; i < n; i++ ) {
            double s = (double)i / steps;

            for ( int j = 0; j < n; j++ ) {
                double t = (double)j / steps;
                points[i][j] = patchRef.evaluate(s, t);
                normals[i][j] = patchRef.evaluateNormal(s, t);
            }
        }

        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(patchRef.getMinMax()),
            withTangentFrames);

        builder.setDoubleSided(true);
        for ( int i = 0; i < steps; i++ ) {
            for ( int j = 0; j < steps; j++ ) {
                addPatchCell(builder, points, normals, i, j, steps);
            }
        }
        return builder.buildArrays();
    }

    /**
    Adds the cell between the grid points (i, j) and (i + 1, j + 1). Normals
    that the patch can not give (degenerate points, i.e. a corner with null
    tangents) are replaced by the normal of the cell, and the cell is wound so
    its front side is the one its normals point to.
    */
    private static void addPatchCell(TriangleArrayBuilder builder,
                                     Vector3Dd[][] points,
                                     Vector3Dd[][] normals, int i, int j,
                                     int steps)
    {
        Vector3Dd p00 = points[i][j];
        Vector3Dd p10 = points[i + 1][j];
        Vector3Dd p11 = points[i + 1][j + 1];
        Vector3Dd p01 = points[i][j + 1];
        Vector3Dd face = p11.subtract(p00).crossProduct(p01.subtract(p10));

        if ( !(face.length() > 1e-15) ) {
            return;
        }
        Vector3Dd n00 = validNormal(normals[i][j], face);
        Vector3Dd n10 = validNormal(normals[i + 1][j], face);
        Vector3Dd n11 = validNormal(normals[i + 1][j + 1], face);
        Vector3Dd n01 = validNormal(normals[i][j + 1], face);
        double u0 = (double)i / steps;
        double u1 = (double)(i + 1) / steps;
        double v0 = (double)j / steps;
        double v1 = (double)(j + 1) / steps;
        Vector3Dd average = n00.add(n10).add(n11).add(n01);

        if ( average.dotProduct(face) >= 0 ) {
            builder.addQuad(p00, n00, u0, v0, p10, n10, u1, v0,
                p11, n11, u1, v1, p01, n01, u0, v1);
        }
        else {
            builder.addQuad(p01, n01, u0, v1, p11, n11, u1, v1,
                p10, n10, u1, v0, p00, n00, u0, v0);
        }
    }

    private static Vector3Dd validNormal(Vector3Dd normal, Vector3Dd fallback)
    {
        if ( normal == null || !(normal.length() > 1e-12) ) {
            return fallback.normalized();
        }
        return normal;
    }

    /// BORROW: `patchRef`: valid during the call.
    public static String subdividedBezierPatchMeshKey(
        SubdividedBezierPatch patchRef)
    {
        return "subdividedbezierpatch/" + System.identityHashCode(patchRef) + "/" +
            BEZIER_TESSELLATION_STEPS;
    }

    /**
    @return the patch tessellated by `BezierPatchTessellator` in
    `BEZIER_TESSELLATION_STEPS` x `BEZIER_TESSELLATION_STEPS` steps, visible
    from both sides, or null if it can not be tessellated
    */
    /// BORROW: `patchRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays
    tessellateSubdividedBezierPatch(SubdividedBezierPatch patchRef,
                                    boolean withTangentFrames)
    {
        /// OWN: used only in this method; released at its end.
        TriangleMesh mesh = BezierPatchTessellator.tessellate(patchRef,
            BEZIER_TESSELLATION_STEPS, BEZIER_TESSELLATION_STEPS);
        if ( mesh == null ) {
            return null;
        }
        return tessellateTriangleMesh(mesh, true, withTangentFrames);
    }

    /**
    Mixes the bits of a number in a hash (FNV-1a, one number at a time)
    */
    private static long mixHash(long hash, double value)
    {
        double positiveZero = value + 0.0;
        long mixed = (hash ^ Double.doubleToRawLongBits(positiveZero)) * 1099511628211L;

        return mixed ^ (mixed >>> 32);
    }

    /**
    The key has the knots, poles and weights of the surface, so an edited
    surface has another one.
    */
    /// BORROW: `surfaceRef`: valid during the call.
    public static String nurbsSurfaceMeshKey(NurbsSurface surfaceRef)
    {
        // The offset basis of FNV-1a, 14695981039346656037
        long hash = 0xcbf29ce484222325L;
        RangedArrayOfDoubles uKnots = surfaceRef.getUKnotSequence();
        RangedArrayOfDoubles vKnots = surfaceRef.getVKnotSequence();

        for ( int i = uKnots.getLower(); i <= uKnots.getUpper(); i++ ) {
            hash = mixHash(hash, uKnots.getValue(i));
        }
        for ( int i = vKnots.getLower(); i <= vKnots.getUpper(); i++ ) {
            hash = mixHash(hash, vKnots.getValue(i));
        }
        for ( int i = 1; i <= surfaceRef.getNumberOfUPoles(); i++ ) {
            for ( int j = 1; j <= surfaceRef.getNumberOfVPoles(); j++ ) {
                Vector3Dd pole = surfaceRef.getPole(i, j);
                hash = mixHash(hash, pole.x());
                hash = mixHash(hash, pole.y());
                hash = mixHash(hash, pole.z());
                hash = mixHash(hash, surfaceRef.getWeight(i, j));
            }
        }
        return "nurbssurface/" + System.identityHashCode(surfaceRef) + "/" +
            surfaceRef.getUDegree() + "/" + surfaceRef.getVDegree() + "/" +
            String.format("%016x", hash);
    }

    /**
    @return the cells of the grid of the surface (see `NurbsSurfaceGrid`),
    with its normals, visible from both sides
    */
    /// BORROW: `surfaceRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateNurbsSurface(
        NurbsSurface surfaceRef, boolean withTangentFrames)
    {
        NurbsSurfaceGrid grid = new NurbsSurfaceGrid(surfaceRef);
        int uLast = grid.getUCount() - 1;
        int vLast = grid.getVCount() - 1;
        double uFirst = grid.getUParameter(0);
        double vFirst = grid.getVParameter(0);
        double uLength = grid.getUParameter(uLast) - uFirst;
        double vLength = grid.getVParameter(vLast) - vFirst;
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(surfaceRef.getMinMax()),
            withTangentFrames);

        builder.setDoubleSided(true);
        for ( int i = 0; i < uLast; i++ ) {
            double u0 = (grid.getUParameter(i) - uFirst) / uLength;
            double u1 = (grid.getUParameter(i + 1) - uFirst) / uLength;

            for ( int j = 0; j < vLast; j++ ) {
                double v0 = (grid.getVParameter(j) - vFirst) / vLength;
                double v1 = (grid.getVParameter(j + 1) - vFirst) / vLength;
                builder.addQuad(
                    grid.getPoint(i, j), grid.getNormal(i, j), u0, v0,
                    grid.getPoint(i + 1, j), grid.getNormal(i + 1, j), u1, v0,
                    grid.getPoint(i + 1, j + 1), grid.getNormal(i + 1, j + 1), u1, v1,
                    grid.getPoint(i, j + 1), grid.getNormal(i, j + 1), u0, v1);
            }
        }
        return builder.buildArrays();
    }

    /// BORROW: `planeRef`: valid during the call.
    public static String infinitePlaneMeshKey(InfinitePlane planeRef)
    {
        return "infiniteplane/" + planeRef.getA() + "/" + planeRef.getB() + "/" +
            planeRef.getC() + "/" + planeRef.getD();
    }

    /**
    @return the point of the plane closest to the origin, two orthonormal
    directions (u, v) on it and its normal n, with (u, v, n) right handed
    */
    /// BORROW: `planeRef`: valid during the call.
    public static Vector3Dd[] calculateInfinitePlaneFrame(InfinitePlane planeRef)
    {
        Vector3Dd n = planeRef.getNormal();
        double length = Math.sqrt(planeRef.getA() * planeRef.getA() +
            planeRef.getB() * planeRef.getB() + planeRef.getC() * planeRef.getC());
        // The plane is a x + b y + c z + d = 0; (a, b, c) may not be unitary
        Vector3Dd center = n.multiply(length > 0 ? -planeRef.getD() / length : 0);
        Vector3Dd reference = Math.abs(n.z()) < 0.9 ? new Vector3Dd(0, 0, 1) :
            new Vector3Dd(1, 0, 0);
        Vector3Dd u = reference.crossProduct(n).normalized();
        Vector3Dd v = n.crossProduct(u).normalized();

        return new Vector3Dd[] { center, u, v, n };
    }

    /**
    @return the bounding box (as given by `Geometry.getMinMax()`) of the
    square of side `INFINITE_PLANE_SIZE` shown for the plane, centered at its
    point closest to the origin
    */
    /// BORROW: `planeRef`: valid during the call.
    public static double[] calculateInfinitePlaneShownMinMax(InfinitePlane planeRef)
    {
        Vector3Dd[] frame = calculateInfinitePlaneFrame(planeRef);
        double[] minmax = new double[] {
            Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE,
            -Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE
        };
        double h = INFINITE_PLANE_SIZE / 2;

        for ( int i = -1; i <= 1; i += 2 ) {
            for ( int j = -1; j <= 1; j += 2 ) {
                Vector3Dd p = frame[0].add(frame[1].multiply(i * h))
                    .add(frame[2].multiply(j * h));
                double[] c = new double[] { p.x(), p.y(), p.z() };

                for ( int k = 0; k < 3; k++ ) {
                    minmax[k] = Math.min(minmax[k], c[k]);
                    minmax[k + 3] = Math.max(minmax[k + 3], c[k]);
                }
            }
        }
        return minmax;
    }

    /**
    @return the square shown for the plane, `INFINITE_PLANE_TILES` x
    `INFINITE_PLANE_TILES` quads, visible from both sides
    */
    /// BORROW: `planeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static TriangleArrayBuilder.TriangleArrays tessellateInfinitePlane(
        InfinitePlane planeRef, boolean withTangentFrames)
    {
        Vector3Dd[] frame = calculateInfinitePlaneFrame(planeRef);
        Vector3Dd center = frame[0];
        Vector3Dd u = frame[1];
        Vector3Dd v = frame[2];
        Vector3Dd n = frame[3];
        int tiles = INFINITE_PLANE_TILES;
        double h = INFINITE_PLANE_SIZE / 2;
        double d = INFINITE_PLANE_SIZE / tiles;
        TriangleArrayBuilder builder = new TriangleArrayBuilder(
            INFINITE_PLANE_SIZE, withTangentFrames);

        builder.setDoubleSided(true);
        for ( int i = 0; i < tiles; i++ ) {
            double a0 = -h + i * d;
            double a1 = a0 + d;

            for ( int j = 0; j < tiles; j++ ) {
                double b0 = -h + j * d;
                double b1 = b0 + d;

                // (u, v, n) is right handed: counterclockwise seen from n
                builder.addQuad(
                    center.add(u.multiply(a0)).add(v.multiply(b0)), n,
                    (double)i / tiles, (double)j / tiles,
                    center.add(u.multiply(a1)).add(v.multiply(b0)), n,
                    (double)(i + 1) / tiles, (double)j / tiles,
                    center.add(u.multiply(a1)).add(v.multiply(b1)), n,
                    (double)(i + 1) / tiles, (double)(j + 1) / tiles,
                    center.add(u.multiply(a0)).add(v.multiply(b1)), n,
                    (double)i / tiles, (double)(j + 1) / tiles);
            }
        }
        return builder.buildArrays();
    }
}
