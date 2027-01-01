#ifndef __GEOMETRY_TESSELLATOR__
#define __GEOMETRY_TESSELLATOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"

class Arrow;
class Box;
class Cone;
class FunctionalExplicitSurface;
class Geometry;
class HeightFieldSolid;
class ImplicitSolid;
class InfinitePlane;
class NurbsSurface;
class ParametricBiCubicPatch;
class Prism;
class QuadMesh;
class QuadricSurface;
class SubdividedBezierPatch;
class Torus;
class TriangleMesh;
class TriangleStripMesh;
class Tube;
class VoxelVolume;

/**
Tessellation of the geometries drawn as triangle meshes, shared by every
adapter that caches GPU meshes (the mesh based renderers of `opengl1` and
`opengl4`):

- `meshKey` gives a string that identifies the mesh of a geometry (equal
  keys give equal meshes), so the adapters keep one GPU mesh per key.
- `tessellate` gives the triangle arrays of the geometry (see
  `TriangleArrayBuilder`), which the adapters only upload.

Both dispatch on the class of the geometry to the methods of each kind
(`coneMeshKey`/`tessellateCone`...), and give null for the geometries that
are not tessellated here. The solids with no parametric tessellation
(quadrics, implicit solids and height fields) are tessellated by
`SolidBoundaryTessellator` within their finite bounds (the unbounded ones
clipped by the cube of `ImplicitSolid::DEFAULT_CLIPPING_HALF_SIZE`).

C++ counterpart of Java's `vsdk.toolkit.render.GeometryTessellator`. C++
port notes:
- Java's null key is an empty string, and the `tessellate*` methods return
  new arrays owned by the caller (NULL for Java's null).
- The numbers of the keys are written as Java writes them
  (`Double::toString`); Java's `System.identityHashCode` is the
  address of the object (`%p`). As in the former `opengl4` renderers, the
  key of a box holds its two corners (a C++ box may be off center), the
  one of a triangle mesh also its sizes, the one of a functional explicit
  surface its bounds, tessellation hints and expression, and the one of a
  parametric patch a weighted sum of its geometry matrices.
- `TriangleMesh` has no double sided flag in C++: `tessellate` and
  `tessellateSolidBoundary` give single sided meshes.
*/
class GeometryTessellator {
public:
    /// Divisions around the axis of cones, tubes and arrows
    enum { SLICES = 32 };
    /// Divisions along the major circle of a torus
    enum { TORUS_MAJOR_SEGMENTS = 48 };
    /// Divisions along the minor circle of a torus
    enum { TORUS_MINOR_SEGMENTS = 24 };
    /// Steps along each parameter of a subdivided Bezier patch
    enum { BEZIER_TESSELLATION_STEPS = 24 };
    /// Cells along the longest side of the bounds of a tessellated solid
    enum { SOLID_BOUNDARY_RESOLUTION = 64 };
    /// Side of the square shown for an infinite plane
    static const double INFINITE_PLANE_SIZE;
    /// Tiles along each side of the square shown for an infinite plane
    enum { INFINITE_PLANE_TILES = 10 };

    //= Dispatch =========================================================

    /**
    @param geometryRef a geometry
    @return a string that identifies its mesh, or an empty one if it is not
    tessellated here
    */
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    static String meshKey(Geometry* geometryRef);

    /**
    @param geometryRef a geometry
    @param withTangentFrames TRUE to build the tangents and binormals
    @return its triangle arrays (owned by the caller), or null if it is not
    tessellated here or it can not be tessellated
    */
    /// BORROW: `geometryRef`: the geometry of the caller; only read during the call; never deleted
    /// here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellate(
        Geometry* geometryRef, BOOLEAN withTangentFrames);

    //= Volumes ==========================================================

    /// BORROW: `coneRef`: valid during the call; never deleted here.
    static String coneMeshKey(const Cone* coneRef);

    /**
    @return the side and the caps of the cone (the top one if its radius is
    not zero), `SLICES` divisions around its axis
    */
    /// BORROW: `coneRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateCone(
        const Cone* coneRef, BOOLEAN withTangentFrames);

    /// BORROW: `arrowRef`: valid during the call; never deleted here.
    static String arrowMeshKey(const Arrow* arrowRef);

    /**
    @param slices divisions around the axis (`SLICES` for the meshes of
    `tessellate`, fewer for the arrows of the gizmos)
    @return the base cylinder (side and bottom cap) and the head cone (side
    and the ring under it) of the arrow
    */
    /// BORROW: `arrowRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateArrow(
        const Arrow* arrowRef, int slices, BOOLEAN withTangentFrames);

    /// BORROW: `boxRef`: valid during the call; never deleted here.
    static String boxMeshKey(const Box* boxRef);

    /**
    @return the six faces of the box
    */
    /// BORROW: `boxRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateBox(
        const Box* boxRef, BOOLEAN withTangentFrames);

    /// BORROW: `torusRef`: valid during the call; never deleted here.
    static String torusMeshKey(const Torus* torusRef);

    /**
    @param majorSegments divisions along the major circle
    (`TORUS_MAJOR_SEGMENTS` for the meshes of `tessellate`)
    @param minorSegments divisions along the minor circle
    (`TORUS_MINOR_SEGMENTS` for the meshes of `tessellate`)
    @return the surface of the torus, majorSegments x minorSegments quads
    */
    /// BORROW: `torusRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateTorus(
        const Torus* torusRef, int majorSegments, int minorSegments,
        BOOLEAN withTangentFrames);

    /**
    @param bigR major radius
    @param smallR minor radius
    @param w angle along the major circle
    @param v angle along the minor circle
    @return the point of the torus at those angles
    */
    static Vector3Dd torusPoint(double bigR, double smallR, double w,
                                double v);

    /**
    @return the unit normal of the torus at the angles w and v
    */
    static Vector3Dd torusNormal(double w, double v);

    /// BORROW: `tubeRef`: valid during the call; never deleted here.
    static String tubeMeshKey(const Tube* tubeRef);

    /**
    @return the walls and caps of the tube (a ring visible from both sides,
    if it is a washer)
    */
    /// BORROW: `tubeRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateTube(
        const Tube* tubeRef, BOOLEAN withTangentFrames);

    /// BORROW: `prismRef`: valid during the call; never deleted here.
    static String prismMeshKey(const Prism* prismRef);

    /**
    @return the walls and the caps of the prism, or null if it has no valid
    parameters
    */
    /// BORROW: `prismRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellatePrism(
        const Prism* prismRef, BOOLEAN withTangentFrames);

    /// BORROW: `volumeRef`: valid during the call; never deleted here.
    static String voxelVolumeMeshKey(const VoxelVolume* volumeRef);

    /**
    @return the boundary faces of the filled voxels (the volume fills the
    cube from -1 to 1), or null if no voxel is filled
    */
    /// BORROW: `volumeRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateVoxelVolume(
        const VoxelVolume* volumeRef, BOOLEAN withTangentFrames);

    /// BORROW: `quadricRef`: valid during the call; never deleted here.
    static String quadricSurfaceMeshKey(const QuadricSurface* quadricRef);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static String implicitSolidMeshKey(ImplicitSolid* solidRef);

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static String heightFieldSolidMeshKey(const HeightFieldSolid* solidRef);

    /**
    @param geometryRef solid with no parametric tessellation
    @return the boundary of the solid, built by `SolidBoundaryTessellator`
    with `SOLID_BOUNDARY_RESOLUTION` cells along the longest side of its
    bounds, or null if its bounds can not be determined or it is empty
    */
    /// BORROW: `geometryRef`: the geometry of the caller; only read during the call; never deleted
    /// here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateSolidBoundary(
        Geometry* geometryRef, BOOLEAN withTangentFrames);

    //= Surfaces =========================================================

    /// BORROW: `meshRef`: valid during the call; never deleted here.
    static String triangleMeshMeshKey(TriangleMesh* meshRef);

    /**
    @param doubleSided TRUE to make it visible from both sides
    @return a copy of the triangles of the mesh (normal +z where it has no
    normals, texture coordinates 0 where it has none), or null if it has no
    vertices or triangles
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateTriangleMesh(
        TriangleMesh* meshRef, BOOLEAN doubleSided, BOOLEAN withTangentFrames);

    /// BORROW: `meshRef`: valid during the call; never deleted here.
    static String quadMeshMeshKey(const QuadMesh* meshRef);

    /**
    @return the quads of the mesh, visible from both sides (the normal of a
    quad, the cross product of its diagonals, where it has no normals), or
    null if it has no vertices or quads; quads with indexes out of range are
    skipped
    */
    /// BORROW: `meshRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateQuadMesh(
        QuadMesh* meshRef, BOOLEAN withTangentFrames);

    /// BORROW: `stripsRef`: valid during the call; never deleted here.
    static String triangleStripMeshMeshKey(
        const TriangleStripMesh* stripsRef);

    /**
    @return the triangles of the strips, visible from both sides (the
    normal of a triangle where a vertex has no normal; degenerate triangles
    skipped), or null if it has no triangles
    */
    /// BORROW: `stripsRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateTriangleStripMesh(
        TriangleStripMesh* stripsRef, BOOLEAN withTangentFrames);

    /// BORROW: `surfaceRef`: valid during the call; never deleted here.
    static String functionalExplicitSurfaceMeshKey(
        const FunctionalExplicitSurface* surfaceRef);

    /**
    @return the triangles of the internal mesh of the surface, visible from
    both sides, with texture coordinates from its x and y bounds, or null if
    it has no valid tessellation (i.e. its function could not be evaluated)
    */
    /// BORROW: `surfaceRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays*
    tessellateFunctionalExplicitSurface(
        const FunctionalExplicitSurface* surfaceRef, BOOLEAN withTangentFrames);

    /// BORROW: `patchRef`: valid during the call; never deleted here.
    static String parametricBiCubicPatchMeshKey(
        const ParametricBiCubicPatch* patchRef);

    /**
    @return the grid of `getApproximationSteps()` x `getApproximationSteps()`
    cells of the patch, visible from both sides
    */
    /// BORROW: `patchRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays*
    tessellateParametricBiCubicPatch(ParametricBiCubicPatch* patchRef,
                                     BOOLEAN withTangentFrames);

    /// BORROW: `patchRef`: valid during the call; never deleted here.
    static String subdividedBezierPatchMeshKey(
        const SubdividedBezierPatch* patchRef);

    /**
    @return the patch tessellated by `BezierPatchTessellator` in
    `BEZIER_TESSELLATION_STEPS` x `BEZIER_TESSELLATION_STEPS` steps, visible
    from both sides, or null if it can not be tessellated
    */
    /// BORROW: `patchRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays*
    tessellateSubdividedBezierPatch(const SubdividedBezierPatch* patchRef,
                                    BOOLEAN withTangentFrames);

    /**
    The key has the knots, poles and weights of the surface, so an edited
    surface has another one.
    */
    /// BORROW: `surfaceRef`: valid during the call; never deleted here.
    static String nurbsSurfaceMeshKey(const NurbsSurface* surfaceRef);

    /**
    @return the cells of the grid of the surface (see `NurbsSurfaceGrid`),
    with its normals, visible from both sides
    */
    /// BORROW: `surfaceRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateNurbsSurface(
        const NurbsSurface* surfaceRef, BOOLEAN withTangentFrames);

    /// BORROW: `planeRef`: valid during the call; never deleted here.
    static String infinitePlaneMeshKey(const InfinitePlane* planeRef);

    /**
    @param outFrameRef receives the point of the plane closest to the origin,
    two orthonormal directions (u, v) on it and its normal n, with (u, v, n)
    right handed
    */
    /// BORROW: `planeRef`, `outFrameRef`: valid during the call; never deleted here.
    static void calculateInfinitePlaneFrame(const InfinitePlane* planeRef,
                                            Vector3Dd outFrameRef[4]);

    /**
    @param outMinMaxRef receives the bounding box (as given by
    `Geometry::getMinMax()`) of the square of side `INFINITE_PLANE_SIZE`
    shown for the plane, centered at its point closest to the origin
    */
    /// BORROW: `planeRef`, `outMinMaxRef`: valid during the call; never deleted here.
    static void calculateInfinitePlaneShownMinMax(const InfinitePlane* planeRef,
                                                  double outMinMaxRef[6]);

    /**
    @return the square shown for the plane, `INFINITE_PLANE_TILES` x
    `INFINITE_PLANE_TILES` quads, visible from both sides
    */
    /// BORROW: `planeRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* tessellateInfinitePlane(
        const InfinitePlane* planeRef, BOOLEAN withTangentFrames);

private:
    GeometryTessellator();

    static String keyOf(const Vector3Dd& v);
    static String keyOf(double value);
    /// BORROW: `objectRef`: valid during the call; never deleted here.
    static String identityOf(const void* objectRef);
    /// OWN (return): new object; the caller deletes it.
    static TriangleArrayBuilder::TriangleArrays* newArrays(
        const TriangleArrayBuilder& builder);
    static void addBoxFace(TriangleArrayBuilder& builder, const Vector3Dd& n,
                           const Vector3Dd& a, const Vector3Dd& b,
                           const Vector3Dd& c, const Vector3Dd& d);
    static void addTubeInternalWall(TriangleArrayBuilder& builder, double r,
                                    double h);
    /// BORROW: `cellRef`, `stepRef`: valid during the call; never deleted here.
    static void addVoxelFace(TriangleArrayBuilder& builder, const int cellRef[3],
                             const double stepRef[3], int axis, BOOLEAN positive);
    static void addPatchCell(TriangleArrayBuilder& builder,
                             const ArrayList<Vector3Dd>& points,
                             const ArrayList<Vector3Dd>& normals,
                             int i, int j, int steps);
    static Vector3Dd validNormal(const Vector3Dd& normal,
                                 const Vector3Dd& fallback);
};

#endif
