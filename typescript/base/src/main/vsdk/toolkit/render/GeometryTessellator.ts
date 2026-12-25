import { Double } from "../../../java/lang/Double.js";
import { identityHashCode } from "../../../java/lang/_IdentityHashCode.js";
import { ArrayList } from "../../../java/util/ArrayList.js";
import { Vector3Dd } from "../common/linealAlgebra/Vector3Dd.js";
import type { Geometry } from "../environment/geometry/Geometry.js";
import { GeometryBounds } from "../environment/geometry/element/GeometryBounds.js";
import { FunctionalExplicitSurface } from "../environment/geometry/surface/FunctionalExplicitSurface.js";
import { InfinitePlane } from "../environment/geometry/surface/InfinitePlane.js";
import { ParametricBiCubicPatch } from "../environment/geometry/surface/ParametricBiCubicPatch.js";
import { QuadMesh } from "../environment/geometry/surface/QuadMesh.js";
import { SubdividedBezierPatch } from "../environment/geometry/surface/SubdividedBezierPatch.js";
import { TriangleMesh } from "../environment/geometry/surface/TriangleMesh.js";
import { TriangleStripMesh } from "../environment/geometry/surface/TriangleStripMesh.js";
import { Arrow } from "../environment/geometry/volume/Arrow.js";
import { BlobSolid } from "../environment/geometry/volume/BlobSolid.js";
import { Box } from "../environment/geometry/volume/Box.js";
import { Cone } from "../environment/geometry/volume/Cone.js";
import { HeightFieldSolid } from "../environment/geometry/volume/HeightFieldSolid.js";
import { ImplicitSolid } from "../environment/geometry/volume/ImplicitSolid.js";
import { PolynomialSurface } from "../environment/geometry/volume/PolynomialSurface.js";
import { Prism } from "../environment/geometry/volume/Prism.js";
import { QuadricSurface } from "../environment/geometry/volume/QuadricSurface.js";
import { Torus } from "../environment/geometry/volume/Torus.js";
import { Tube } from "../environment/geometry/volume/Tube.js";
import { VoxelVolume } from "../environment/geometry/volume/VoxelVolume.js";
import { SimpleBody } from "../environment/scene/SimpleBody.js";
import { BezierPatchTessellator } from "../processing/BezierPatchTessellator.js";
import { SolidBoundaryTessellationReport } from "../processing/SolidBoundaryTessellationReport.js";
import { SolidBoundaryTessellator } from "../processing/SolidBoundaryTessellator.js";
import { TriangleArrayBuilder } from "./TriangleArrayBuilder.js";

type TriangleArrays = TriangleArrayBuilder.TriangleArrays;

/** Java's `"" + double`: the text of `Double.toString`. */
function d(value: number): string {
    return Double.toString(value);
}

/**
Port of `vsdk.toolkit.render.GeometryTessellator`.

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

The doubles of the keys are written as Java writes them (`Double.toString`),
and `System.identityHashCode` is the `identityHashCode` of the Java layer.
*/
export class GeometryTessellator {
    /// Divisions around the axis of cones, tubes and arrows
    public static readonly SLICES = 32;
    /// Divisions along the major circle of a torus
    public static readonly TORUS_MAJOR_SEGMENTS = 48;
    /// Divisions along the minor circle of a torus
    public static readonly TORUS_MINOR_SEGMENTS = 24;
    /// Steps along each parameter of a subdivided Bezier patch
    public static readonly BEZIER_TESSELLATION_STEPS = 24;
    /// Cells along the longest side of the bounds of a tessellated solid
    public static readonly SOLID_BOUNDARY_RESOLUTION = 64;
    /// Side of the square shown for an infinite plane
    public static readonly INFINITE_PLANE_SIZE = 20.0;
    /// Tiles along each side of the square shown for an infinite plane
    public static readonly INFINITE_PLANE_TILES = 10;

    private constructor() {}

    //= Dispatch ===========================================================

    /**
    @param geometry a geometry
    @return a string that identifies its mesh, or null if it is not
    tessellated here
    */
    public static meshKey(geometry: Geometry | null): string | null {
        const G = GeometryTessellator;
        if (geometry instanceof Cone) {
            return G.coneMeshKey(geometry);
        }
        if (geometry instanceof Arrow) {
            return G.arrowMeshKey(geometry);
        }
        if (geometry instanceof Box) {
            return G.boxMeshKey(geometry);
        }
        if (geometry instanceof Torus) {
            return G.torusMeshKey(geometry);
        }
        if (geometry instanceof Tube) {
            return G.tubeMeshKey(geometry);
        }
        if (geometry instanceof Prism) {
            return G.prismMeshKey(geometry);
        }
        if (geometry instanceof TriangleMesh) {
            return G.triangleMeshMeshKey(geometry);
        }
        if (geometry instanceof QuadMesh) {
            return G.quadMeshMeshKey(geometry);
        }
        if (geometry instanceof TriangleStripMesh) {
            return G.triangleStripMeshMeshKey(geometry);
        }
        if (geometry instanceof FunctionalExplicitSurface) {
            return G.functionalExplicitSurfaceMeshKey(geometry);
        }
        if (geometry instanceof ParametricBiCubicPatch) {
            return G.parametricBiCubicPatchMeshKey(geometry);
        }
        if (geometry instanceof SubdividedBezierPatch) {
            return G.subdividedBezierPatchMeshKey(geometry);
        }
        if (geometry instanceof InfinitePlane) {
            return G.infinitePlaneMeshKey(geometry);
        }
        if (geometry instanceof VoxelVolume) {
            return G.voxelVolumeMeshKey(geometry);
        }
        if (geometry instanceof QuadricSurface) {
            return G.quadricSurfaceMeshKey(geometry);
        }
        if (geometry instanceof ImplicitSolid) {
            return G.implicitSolidMeshKey(geometry);
        }
        if (geometry instanceof HeightFieldSolid) {
            return G.heightFieldSolidMeshKey(geometry);
        }
        return null;
    }

    /**
    @param geometry a geometry
    @param withTangentFrames true to build the tangents and binormals
    @return its triangle arrays, or null if it is not tessellated here or it
    can not be tessellated
    */
    public static tessellate(geometry: Geometry | null, withTangentFrames: boolean): TriangleArrays | null {
        const G = GeometryTessellator;
        if (geometry instanceof Cone) {
            return G.tessellateCone(geometry, withTangentFrames);
        }
        if (geometry instanceof Arrow) {
            return G.tessellateArrow(geometry, G.SLICES, withTangentFrames);
        }
        if (geometry instanceof Box) {
            return G.tessellateBox(geometry, withTangentFrames);
        }
        if (geometry instanceof Torus) {
            return G.tessellateTorus(geometry, withTangentFrames);
        }
        if (geometry instanceof Tube) {
            return G.tessellateTube(geometry, withTangentFrames);
        }
        if (geometry instanceof Prism) {
            return G.tessellatePrism(geometry, withTangentFrames);
        }
        if (geometry instanceof TriangleMesh) {
            return G.tessellateTriangleMesh(geometry, geometry.isDoubleSided(), withTangentFrames);
        }
        if (geometry instanceof QuadMesh) {
            return G.tessellateQuadMesh(geometry, withTangentFrames);
        }
        if (geometry instanceof TriangleStripMesh) {
            return G.tessellateTriangleStripMesh(geometry, withTangentFrames);
        }
        if (geometry instanceof FunctionalExplicitSurface) {
            return G.tessellateFunctionalExplicitSurface(geometry, withTangentFrames);
        }
        if (geometry instanceof ParametricBiCubicPatch) {
            return G.tessellateParametricBiCubicPatch(geometry, withTangentFrames);
        }
        if (geometry instanceof SubdividedBezierPatch) {
            return G.tessellateSubdividedBezierPatch(geometry, withTangentFrames);
        }
        if (geometry instanceof InfinitePlane) {
            return G.tessellateInfinitePlane(geometry, withTangentFrames);
        }
        if (geometry instanceof VoxelVolume) {
            return G.tessellateVoxelVolume(geometry, withTangentFrames);
        }
        if (
            geometry instanceof QuadricSurface ||
            geometry instanceof ImplicitSolid ||
            geometry instanceof HeightFieldSolid
        ) {
            return G.tessellateSolidBoundary(geometry, withTangentFrames);
        }
        return null;
    }

    /** Exact text of the coordinates, as `Vector3Dd.toString` rounds them */
    private static keyOf(v: Vector3Dd): string {
        return d(v.x()) + "," + d(v.y()) + "," + d(v.z());
    }

    //= Volumes ============================================================

    public static coneMeshKey(cone: Cone): string {
        return "cone/" + d(cone.getBottomRadius()) + "/" + d(cone.getTopRadius()) + "/" + d(cone.getHeight());
    }

    /**
    @return the side and the caps of the cone (the top one if its radius is
    not zero), `SLICES` divisions around its axis
    */
    public static tessellateCone(cone: Cone, withTangentFrames: boolean): TriangleArrays {
        const SLICES = GeometryTessellator.SLICES;
        const r1 = cone.getBottomRadius();
        const r2 = cone.getTopRadius();
        const h = cone.getHeight();
        const builder = new TriangleArrayBuilder(Math.max(Math.max(r1, r2), h), withTangentFrames);

        builder.addFrustum(0, r1, h, r2, SLICES);
        builder.addDisk(0, 0, r1, false, SLICES);
        if (r2 > 0.0) {
            builder.addDisk(h, 0, r2, true, SLICES);
        }
        return builder.buildArrays();
    }

    public static arrowMeshKey(arrow: Arrow): string {
        return (
            "arrow/" +
            d(arrow.getBaseLength()) +
            "/" +
            d(arrow.getHeadLength()) +
            "/" +
            d(arrow.getBaseRadius()) +
            "/" +
            d(arrow.getHeadRadius())
        );
    }

    /**
    @param slices divisions around the axis (`SLICES` for the meshes of
    `tessellate`, fewer for the arrows of the gizmos)
    @return the base cylinder (side and bottom cap) and the head cone (side
    and the ring under it) of the arrow
    */
    public static tessellateArrow(arrow: Arrow, slices: number, withTangentFrames: boolean): TriangleArrays {
        const h1 = arrow.getBaseLength();
        const h2 = arrow.getHeadLength();
        const r1 = arrow.getBaseRadius();
        const r2 = arrow.getHeadRadius();
        const builder = new TriangleArrayBuilder(h1 + h2, withTangentFrames);

        builder.addFrustum(0, r1, h1, r1, slices);
        builder.addDisk(0, 0, r1, false, slices);
        builder.addFrustum(h1, r2, h1 + h2, 0, slices);
        builder.addDisk(h1, r1, r2, false, slices);
        return builder.buildArrays();
    }

    public static boxMeshKey(box: Box): string {
        const bounds: Vector3Dd[] = box.getRawBounds();
        return (
            "box/" +
            d(bounds[0]!.x()) +
            "/" +
            d(bounds[0]!.y()) +
            "/" +
            d(bounds[0]!.z()) +
            "/" +
            d(bounds[1]!.x()) +
            "/" +
            d(bounds[1]!.y()) +
            "/" +
            d(bounds[1]!.z())
        );
    }

    /**
    @return the six faces of the box
    */
    public static tessellateBox(box: Box, withTangentFrames: boolean): TriangleArrays {
        const size = box.getSize();
        const bounds: Vector3Dd[] = box.getRawBounds();
        const x0: number = bounds[0]!.x();
        const y0: number = bounds[0]!.y();
        const z0: number = bounds[0]!.z();
        const x1: number = bounds[1]!.x();
        const y1: number = bounds[1]!.y();
        const z1: number = bounds[1]!.z();
        const builder = new TriangleArrayBuilder(Math.max(size.x(), Math.max(size.y(), size.z())), withTangentFrames);
        const f = GeometryTessellator.addBoxFace;
        const V = (x: number, y: number, z: number): Vector3Dd => new Vector3Dd(x, y, z);

        // Each face is given counterclockwise seen from outside
        f(builder, V(0, 0, -1), V(x0, y0, z0), V(x0, y1, z0), V(x1, y1, z0), V(x1, y0, z0));
        f(builder, V(0, 0, 1), V(x0, y0, z1), V(x1, y0, z1), V(x1, y1, z1), V(x0, y1, z1));
        f(builder, V(0, -1, 0), V(x0, y0, z1), V(x0, y0, z0), V(x1, y0, z0), V(x1, y0, z1));
        f(builder, V(-1, 0, 0), V(x0, y1, z1), V(x0, y1, z0), V(x0, y0, z0), V(x0, y0, z1));
        f(builder, V(0, 1, 0), V(x1, y1, z1), V(x1, y1, z0), V(x0, y1, z0), V(x0, y1, z1));
        f(builder, V(1, 0, 0), V(x1, y0, z1), V(x1, y0, z0), V(x1, y1, z0), V(x1, y1, z1));
        return builder.buildArrays();
    }

    /**
    Adds a face whose vertices are given in the order upper left, lower left,
    lower right, upper right as seen from outside (the Jogl2 texture layout),
    and which is wound so its front side looks outside.
    */
    private static addBoxFace(
        builder: TriangleArrayBuilder,
        n: Vector3Dd,
        a: Vector3Dd,
        b: Vector3Dd,
        c: Vector3Dd,
        dd: Vector3Dd,
    ): void {
        const winding = b.subtract(a).crossProduct(c.subtract(b));

        if (winding.dotProduct(n) >= 0) {
            builder.addQuad(a, n, 0, 1, b, n, 0, 0, c, n, 1, 0, dd, n, 1, 1);
        } else {
            builder.addQuad(dd, n, 1, 1, c, n, 1, 0, b, n, 0, 0, a, n, 0, 1);
        }
    }

    public static torusMeshKey(torus: Torus): string {
        return "torus/" + d(torus.getMajorRadius()) + "/" + d(torus.getMinorRadius());
    }

    /**
    @return the surface of the torus, `TORUS_MAJOR_SEGMENTS` x
    `TORUS_MINOR_SEGMENTS` quads
    */
    public static tessellateTorus(torus: Torus, withTangentFrames: boolean): TriangleArrays {
        const G = GeometryTessellator;
        const bigR = torus.getMajorRadius();
        const smallR = torus.getMinorRadius();
        const builder = new TriangleArrayBuilder(bigR + smallR, withTangentFrames);
        const nw = G.TORUS_MAJOR_SEGMENTS;
        const nv = G.TORUS_MINOR_SEGMENTS;

        for (let i = 0; i < nw; i++) {
            const w0 = (2 * Math.PI * i) / nw;
            const w1 = (2 * Math.PI * (i + 1)) / nw;

            for (let j = 0; j < nv; j++) {
                const v0 = (2 * Math.PI * j) / nv;
                const v1 = (2 * Math.PI * (j + 1)) / nv;

                builder.addQuad(
                    G.torusPoint(bigR, smallR, w0, v0),
                    G.torusNormal(w0, v0),
                    i / nw,
                    j / nv,
                    G.torusPoint(bigR, smallR, w1, v0),
                    G.torusNormal(w1, v0),
                    (i + 1) / nw,
                    j / nv,
                    G.torusPoint(bigR, smallR, w1, v1),
                    G.torusNormal(w1, v1),
                    (i + 1) / nw,
                    (j + 1) / nv,
                    G.torusPoint(bigR, smallR, w0, v1),
                    G.torusNormal(w0, v1),
                    i / nw,
                    (j + 1) / nv,
                );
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
    public static torusPoint(bigR: number, smallR: number, w: number, v: number): Vector3Dd {
        return new Vector3Dd(
            (bigR + smallR * Math.cos(v)) * Math.cos(w),
            (bigR + smallR * Math.cos(v)) * Math.sin(w),
            smallR * Math.sin(v),
        );
    }

    /**
    @return the unit normal of the torus at the angles w and v
    */
    public static torusNormal(w: number, v: number): Vector3Dd {
        return new Vector3Dd(Math.cos(v) * Math.cos(w), Math.cos(v) * Math.sin(w), Math.sin(v));
    }

    public static tubeMeshKey(tube: Tube): string {
        return "tube/" + d(tube.getInternalRadius()) + "/" + d(tube.getExternalRadius()) + "/" + d(tube.getHeight());
    }

    /**
    @return the walls and caps of the tube (a ring visible from both sides,
    if it is a washer)
    */
    public static tessellateTube(tube: Tube, withTangentFrames: boolean): TriangleArrays {
        const SLICES = GeometryTessellator.SLICES;
        const ri = tube.getInternalRadius();
        const re = tube.getExternalRadius();
        const h = tube.getHeight();
        const builder = new TriangleArrayBuilder(Math.max(re, h), withTangentFrames);

        if (tube.isWasher()) {
            builder.addDisk(0, ri, re, true, SLICES);
            builder.setDoubleSided(true);
            return builder.buildArrays();
        }
        builder.addFrustum(0, re, h, re, SLICES);
        if (ri > 0.0) {
            GeometryTessellator.addTubeInternalWall(builder, ri, h);
        }
        builder.addDisk(0, ri, re, false, SLICES);
        builder.addDisk(h, ri, re, true, SLICES);
        return builder.buildArrays();
    }

    /**
    The internal wall faces the axis: its quads go clockwise seen from
    outside the hole, with normals pointing to the axis.
    */
    private static addTubeInternalWall(builder: TriangleArrayBuilder, r: number, h: number): void {
        const SLICES = GeometryTessellator.SLICES;
        for (let i = 0; i < SLICES; i++) {
            const a0 = (2 * Math.PI * i) / SLICES;
            const a1 = (2 * Math.PI * (i + 1)) / SLICES;
            const c0 = Math.cos(a0);
            const s0 = Math.sin(a0);
            const c1 = Math.cos(a1);
            const s1 = Math.sin(a1);
            const n0 = new Vector3Dd(-c0, -s0, 0);
            const n1 = new Vector3Dd(-c1, -s1, 0);
            const u0 = i / SLICES;
            const u1 = (i + 1) / SLICES;

            builder.addQuad(
                new Vector3Dd(r * c1, r * s1, 0),
                n1,
                u1,
                0,
                new Vector3Dd(r * c0, r * s0, 0),
                n0,
                u0,
                0,
                new Vector3Dd(r * c0, r * s0, h),
                n0,
                u0,
                1,
                new Vector3Dd(r * c1, r * s1, h),
                n1,
                u1,
                1,
            );
        }
    }

    public static prismMeshKey(prism: Prism): string {
        const base = prism.getBase();
        let key = "prism/" + d(prism.getHeight()) + "/" + base.size();
        for (let i = 0; i < base.size(); i++) {
            key += "/" + d(base.get(i).x()) + "/" + d(base.get(i).y());
        }
        return key;
    }

    /**
    @return the walls and the caps of the prism, or null if it has no valid
    parameters
    */
    public static tessellatePrism(prism: Prism, withTangentFrames: boolean): TriangleArrays | null {
        const triangles = new ArrayList<number>();
        if (!prism.hasValidParameters() || prism.triangulateBase(triangles) <= 0) {
            return null;
        }
        const base = prism.getBase();
        const n = base.size();
        const h = prism.getHeight();
        const r = prism.getCircumradius();
        const builder = new TriangleArrayBuilder(Math.max(2 * r, h), withTangentFrames);

        // Texture coordinates as `Prism.doExtraInformation`: the caps are
        // mapped from the box of the base, the walls around the perimeter
        let minX = base.get(0).x();
        let minY = base.get(0).y();
        let maxX = minX;
        let maxY = minY;
        for (let i = 1; i < n; i++) {
            minX = Math.min(minX, base.get(i).x());
            minY = Math.min(minY, base.get(i).y());
            maxX = Math.max(maxX, base.get(i).x());
            maxY = Math.max(maxY, base.get(i).y());
        }
        const width = maxX - minX;
        const depth = maxY - minY;

        //- Walls: the base is counterclockwise, the exterior on the right -
        for (let i = 0; i < n; i++) {
            const a = base.get(i);
            const b = base.get((i + 1) % n);
            const ex = b.x() - a.x();
            const ey = b.y() - a.y();
            const length = Math.sqrt(ex * ex + ey * ey);
            const normal = new Vector3Dd(ey / length, -ex / length, 0);
            const u0 = i / n;
            const u1 = (i + 1) / n;
            builder.addQuad(
                new Vector3Dd(a.x(), a.y(), 0),
                normal,
                u0,
                0,
                new Vector3Dd(b.x(), b.y(), 0),
                normal,
                u1,
                0,
                new Vector3Dd(b.x(), b.y(), h),
                normal,
                u1,
                1,
                new Vector3Dd(a.x(), a.y(), h),
                normal,
                u0,
                1,
            );
        }

        //- Caps -----------------------------------------------------------
        const up = new Vector3Dd(0, 0, 1);
        const down = new Vector3Dd(0, 0, -1);
        for (let i = 0; i < triangles.size(); i += 3) {
            const a = base.get(triangles.get(i));
            const b = base.get(triangles.get(i + 1));
            const c = base.get(triangles.get(i + 2));
            const ua = (a.x() - minX) / width;
            const va = (a.y() - minY) / depth;
            const ub = (b.x() - minX) / width;
            const vb = (b.y() - minY) / depth;
            const uc = (c.x() - minX) / width;
            const vc = (c.y() - minY) / depth;
            builder.addTriangle(
                new Vector3Dd(a.x(), a.y(), h),
                up,
                ua,
                va,
                new Vector3Dd(b.x(), b.y(), h),
                up,
                ub,
                vb,
                new Vector3Dd(c.x(), c.y(), h),
                up,
                uc,
                vc,
            );
            builder.addTriangle(
                new Vector3Dd(a.x(), a.y(), 0),
                down,
                ua,
                va,
                new Vector3Dd(c.x(), c.y(), 0),
                down,
                uc,
                vc,
                new Vector3Dd(b.x(), b.y(), 0),
                down,
                ub,
                vb,
            );
        }
        return builder.buildArrays();
    }

    public static voxelVolumeMeshKey(volume: VoxelVolume): string {
        return "voxelvolume/" + identityHashCode(volume) + "/" + volume.getThreshold();
    }

    /**
    @return the boundary faces of the filled voxels (the volume fills the
    cube from -1 to 1), or null if no voxel is filled
    */
    public static tessellateVoxelVolume(volume: VoxelVolume, withTangentFrames: boolean): TriangleArrays | null {
        const size = [volume.getXSize(), volume.getYSize(), volume.getZSize()];
        const step = [2.0 / size[0]!, 2.0 / size[1]!, 2.0 / size[2]!];
        const builder = new TriangleArrayBuilder(2.0, withTangentFrames);
        let faceCount = 0;

        for (let z = 0; z < size[2]!; z++) {
            for (let y = 0; y < size[1]!; y++) {
                for (let x = 0; x < size[0]!; x++) {
                    if (!volume.isFilled(x, y, z)) {
                        continue;
                    }
                    const cell = [x, y, z];
                    for (let axis = 0; axis < 3; axis++) {
                        for (let side = -1; side <= 1; side += 2) {
                            const neighbor = [x, y, z];
                            neighbor[axis]! += side;
                            if (!volume.isFilled(neighbor[0]!, neighbor[1]!, neighbor[2]!)) {
                                GeometryTessellator.addVoxelFace(builder, cell, step, axis, side > 0);
                                faceCount++;
                            }
                        }
                    }
                }
            }
        }
        if (faceCount === 0) {
            return null;
        }
        return builder.buildArrays();
    }

    /**
    Adds the face of a voxel perpendicular to an axis (0: x, 1: y, 2: z),
    on its positive side or not, counterclockwise seen from outside.
    */
    private static addVoxelFace(
        builder: TriangleArrayBuilder,
        cell: number[],
        step: number[],
        axis: number,
        positive: boolean,
    ): void {
        // The other two axes, in cyclic order, so u x v points along +axis
        const uAxis = (axis + 1) % 3;
        const vAxis = (axis + 2) % 3;
        const base = [0, 0, 0];
        const u = [0, 0, 0];
        const v = [0, 0, 0];
        const n = [0, 0, 0];

        for (let i = 0; i < 3; i++) {
            base[i] = cell[i]! * step[i]! - 1;
        }
        if (positive) {
            base[axis]! += step[axis]!;
        }
        u[uAxis] = step[uAxis]!;
        v[vAxis] = step[vAxis]!;
        n[axis] = positive ? 1 : -1;

        const [b0, b1, b2] = base as [number, number, number];
        const [u0, u1, u2] = u as [number, number, number];
        const [v0, v1, v2] = v as [number, number, number];
        const p0 = new Vector3Dd(b0, b1, b2);
        const p1 = new Vector3Dd(b0 + u0, b1 + u1, b2 + u2);
        const p2 = new Vector3Dd(b0 + u0 + v0, b1 + u1 + v1, b2 + u2 + v2);
        const p3 = new Vector3Dd(b0 + v0, b1 + v1, b2 + v2);
        const normal = new Vector3Dd(n[0]!, n[1]!, n[2]!);

        if (positive) {
            builder.addQuad(p0, normal, 0, 0, p1, normal, 1, 0, p2, normal, 1, 1, p3, normal, 0, 1);
        } else {
            builder.addQuad(p0, normal, 0, 0, p3, normal, 0, 1, p2, normal, 1, 1, p1, normal, 1, 0);
        }
    }

    public static quadricSurfaceMeshKey(quadric: QuadricSurface): string {
        const k = GeometryTessellator.keyOf;
        return (
            "quadric/" +
            k(quadric.squareCoefficients()) +
            "/" +
            k(quadric.mixedCoefficients()) +
            "/" +
            k(quadric.linearCoefficients()) +
            "/" +
            d(quadric.constantCoefficient()) +
            "/" +
            GeometryTessellator.SOLID_BOUNDARY_RESOLUTION
        );
    }

    public static implicitSolidMeshKey(solid: ImplicitSolid): string {
        const RES = GeometryTessellator.SOLID_BOUNDARY_RESOLUTION;
        if (solid instanceof BlobSolid) {
            let key = "blob/" + d(solid.getThreshold());
            for (let i = 0; i < solid.getComponentCount(); i++) {
                const c = solid.getComponent(i);
                key +=
                    "/" + GeometryTessellator.keyOf(c.getCenter()) + "/" + d(c.getRadius()) + "/" + d(c.getStrength());
            }
            return key + "/" + RES;
        }
        if (solid instanceof PolynomialSurface) {
            const coefficients = solid.getCoefficients();
            // Java `Arrays.toString(double[])`
            const text = coefficients === null ? "null" : "[" + Array.from(coefficients, (c) => d(c)).join(", ") + "]";
            return "polynomial/" + solid.getOrder() + "/" + text + "/" + RES;
        }
        return "tessellatedsolid/" + identityHashCode(solid) + "/" + RES;
    }

    public static heightFieldSolidMeshKey(solid: HeightFieldSolid): string {
        return "tessellatedsolid/" + identityHashCode(solid) + "/" + GeometryTessellator.SOLID_BOUNDARY_RESOLUTION;
    }

    /**
    @param geometry solid with no parametric tessellation
    @return the boundary of the solid, built by `SolidBoundaryTessellator`
    with `SOLID_BOUNDARY_RESOLUTION` cells along the longest side of its
    bounds, or null if its bounds can not be determined or it is empty
    */
    public static tessellateSolidBoundary(geometry: Geometry, withTangentFrames: boolean): TriangleArrays | null {
        const bounds = new GeometryBounds();
        geometry.getBounds(bounds);
        if (bounds.getKind() === GeometryBounds.Kind.Unbounded) {
            const c = ImplicitSolid.DEFAULT_CLIPPING_HALF_SIZE;
            bounds.setFinite(new Vector3Dd(-c, -c, -c), new Vector3Dd(c, c, c));
        }
        if (bounds.getKind() !== GeometryBounds.Kind.Finite) {
            return null;
        }
        const body = new SimpleBody();
        // cpp setGeometryReference (borrowed); the same under garbage collection.
        body.setGeometry(geometry);
        const report = new SolidBoundaryTessellationReport();
        const size = TriangleArrayBuilder.characteristicSize([
            bounds.getMinimum().x(),
            bounds.getMinimum().y(),
            bounds.getMinimum().z(),
            bounds.getMaximum().x(),
            bounds.getMaximum().y(),
            bounds.getMaximum().z(),
        ]);
        // The margin keeps the extreme points of the solid inside the region
        const mesh = SolidBoundaryTessellator.tessellate(
            body,
            bounds.inflated(1e-3 * size),
            GeometryTessellator.SOLID_BOUNDARY_RESOLUTION,
            report,
        );
        if (mesh === null) {
            return null;
        }
        return GeometryTessellator.tessellateTriangleMesh(mesh, mesh.isDoubleSided(), withTangentFrames);
    }

    //= Surfaces ===========================================================

    public static triangleMeshMeshKey(mesh: TriangleMesh): string {
        return "trianglemesh/" + identityHashCode(mesh);
    }

    /**
    @param doubleSided true to make it visible from both sides
    @return a copy of the triangles of the mesh (normal +z where it has no
    normals, texture coordinates 0 where it has none), or null if it has no
    vertices or triangles
    */
    public static tessellateTriangleMesh(
        mesh: TriangleMesh,
        doubleSided: boolean,
        withTangentFrames: boolean,
    ): TriangleArrays | null {
        const p = mesh.getVertexPositions();
        const idx = mesh.getTriangleIndexes();
        if (p === null || idx === null) {
            return null;
        }
        const builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(mesh.getMinMax()),
            withTangentFrames,
        );
        const n = mesh.getVertexNormals();
        const uv = mesh.getVertexUvs();

        builder.setDoubleSided(doubleSided);
        for (let t = 0; t + 2 < idx.length; t += 3) {
            const pos: Vector3Dd[] = [];
            const nor: Vector3Dd[] = [];
            const u = [0, 0, 0];
            const v = [0, 0, 0];

            for (let k = 0; k < 3; k++) {
                const i = idx[t + k]!;
                pos[k] = new Vector3Dd(p[3 * i]!, p[3 * i + 1]!, p[3 * i + 2]!);
                nor[k] =
                    n !== null && n.length >= 3 * i + 3
                        ? new Vector3Dd(n[3 * i]!, n[3 * i + 1]!, n[3 * i + 2]!)
                        : new Vector3Dd(0, 0, 1);
                if (uv !== null && uv.length >= 2 * i + 2) {
                    u[k] = uv[2 * i]!;
                    v[k] = uv[2 * i + 1]!;
                }
            }
            builder.addTriangle(
                pos[0]!,
                nor[0]!,
                u[0]!,
                v[0]!,
                pos[1]!,
                nor[1]!,
                u[1]!,
                v[1]!,
                pos[2]!,
                nor[2]!,
                u[2]!,
                v[2]!,
            );
        }
        return builder.buildArrays();
    }

    public static quadMeshMeshKey(mesh: QuadMesh): string {
        return "quadmesh/" + identityHashCode(mesh);
    }

    /**
    @return the quads of the mesh, visible from both sides (the normal of a
    quad, the cross product of its diagonals, where it has no normals), or
    null if it has no vertices or quads; quads with indexes out of range are
    skipped
    */
    public static tessellateQuadMesh(mesh: QuadMesh, withTangentFrames: boolean): TriangleArrays | null {
        const p = mesh.getVertexPositions();
        const n = mesh.getVertexNormals();
        const uv = mesh.getVertexUvs();
        const idx = mesh.getQuadIndices();
        const numVertices = p !== null ? Math.trunc(p.length / 3) : 0;

        if (p === null || idx === null || mesh.getNumQuads() <= 0) {
            return null;
        }
        const builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(mesh.getMinMax()),
            withTangentFrames,
        );
        builder.setDoubleSided(true);
        for (let q = 0; q < mesh.getNumQuads() && 4 * q + 3 < idx.length; q++) {
            const pos: Vector3Dd[] = [];
            const nor: (Vector3Dd | null)[] = [null, null, null, null];
            const u = [0, 0, 0, 0];
            const v = [0, 0, 0, 0];
            let valid = true;

            for (let k = 0; k < 4; k++) {
                const i = idx[4 * q + k]!;
                if (i < 0 || i >= numVertices) {
                    valid = false;
                    break;
                }
                pos[k] = new Vector3Dd(p[3 * i]!, p[3 * i + 1]!, p[3 * i + 2]!);
                nor[k] =
                    n !== null && n.length >= 3 * i + 3 ? new Vector3Dd(n[3 * i]!, n[3 * i + 1]!, n[3 * i + 2]!) : null;
                if (uv !== null && uv.length >= 2 * i + 2) {
                    u[k] = uv[2 * i]!;
                    v[k] = uv[2 * i + 1]!;
                }
            }
            if (!valid) {
                continue;
            }
            // Normal of the quad: cross product of its diagonals
            let face = pos[2]!.subtract(pos[0]!).crossProduct(pos[3]!.subtract(pos[1]!));
            if (!(face.length() > 0)) {
                face = new Vector3Dd(0, 0, 1);
            }
            for (let k = 0; k < 4; k++) {
                const nk = nor[k];
                if (nk === null || nk === undefined || !(nk.length() > 0)) {
                    nor[k] = face;
                }
            }
            builder.addQuad(
                pos[0]!,
                nor[0]!,
                u[0]!,
                v[0]!,
                pos[1]!,
                nor[1]!,
                u[1]!,
                v[1]!,
                pos[2]!,
                nor[2]!,
                u[2]!,
                v[2]!,
                pos[3]!,
                nor[3]!,
                u[3]!,
                v[3]!,
            );
        }
        return builder.buildArrays();
    }

    public static triangleStripMeshMeshKey(strips: TriangleStripMesh): string {
        return "trianglestripmesh/" + identityHashCode(strips);
    }

    /**
    @return the triangles of the strips, visible from both sides (the
    normal of a triangle where a vertex has no normal; degenerate triangles
    skipped), or null if it has no triangles
    */
    public static tessellateTriangleStripMesh(
        strips: TriangleStripMesh,
        withTangentFrames: boolean,
    ): TriangleArrays | null {
        const mesh = strips.exportToTriangleMesh();
        if (mesh === null || mesh.getNumTriangles() <= 0) {
            return null;
        }
        const p = mesh.getVertexPositions()!;
        const idx = mesh.getTriangleIndexes()!;
        const builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(strips.getMinMax()),
            withTangentFrames,
        );
        builder.setDoubleSided(true);
        for (let t = 0; t + 2 < idx.length; t += 3) {
            const pos: Vector3Dd[] = [];
            const nor: (Vector3Dd | null)[] = [null, null, null];

            for (let k = 0; k < 3; k++) {
                const i = idx[t + k]!;
                pos[k] = new Vector3Dd(p[3 * i]!, p[3 * i + 1]!, p[3 * i + 2]!);
                nor[k] = strips.getVertexAt(i).getNormal();
            }
            const face = pos[1]!.subtract(pos[0]!).crossProduct(pos[2]!.subtract(pos[0]!));
            if (!(face.length() > 0)) {
                continue;
            }
            for (let k = 0; k < 3; k++) {
                const nk = nor[k];
                if (nk === null || nk === undefined || !(nk.length() > 0)) {
                    nor[k] = face;
                }
            }
            builder.addTriangle(pos[0]!, nor[0]!, 0, 0, pos[1]!, nor[1]!, 0, 0, pos[2]!, nor[2]!, 0, 0);
        }
        return builder.buildArrays();
    }

    public static functionalExplicitSurfaceMeshKey(surface: FunctionalExplicitSurface): string {
        return (
            "functionalexplicitsurface/" +
            identityHashCode(surface) +
            "/" +
            identityHashCode(surface.getInternalTriangleMesh())
        );
    }

    /**
    @return the triangles of the internal mesh of the surface, visible from
    both sides, with texture coordinates from its x and y bounds, or null if
    it has no valid tessellation (i.e. its function could not be evaluated)
    */
    public static tessellateFunctionalExplicitSurface(
        surface: FunctionalExplicitSurface,
        withTangentFrames: boolean,
    ): TriangleArrays | null {
        const mesh: TriangleMesh | null = surface.getInternalTriangleMesh();

        if (mesh === null) {
            return null;
        }
        const p = mesh.getVertexPositions();
        const n = mesh.getVertexNormals();
        const idx = mesh.getTriangleIndexes();

        if (p === null || idx === null || idx.length < 3) {
            return null;
        }
        const sizeX = surface.getMaxXBound() - surface.getMinXBound();
        const sizeY = surface.getMaxYBound() - surface.getMinYBound();
        const sizeZ = surface.getMaxZBound() - surface.getMinZBound();
        const builder = new TriangleArrayBuilder(
            Math.max(Math.abs(sizeX), Math.max(Math.abs(sizeY), Math.abs(sizeZ))),
            withTangentFrames,
        );
        const pos: Vector3Dd[] = [];
        const nor: (Vector3Dd | null)[] = [null, null, null];
        const u = [0, 0, 0];
        const v = [0, 0, 0];

        builder.setDoubleSided(true);
        for (let t = 0; t + 2 < idx.length; t += 3) {
            for (let k = 0; k < 3; k++) {
                const i = idx[t + k]!;

                pos[k] = new Vector3Dd(p[3 * i]!, p[3 * i + 1]!, p[3 * i + 2]!);
                nor[k] =
                    n !== null && n.length >= 3 * i + 3 ? new Vector3Dd(n[3 * i]!, n[3 * i + 1]!, n[3 * i + 2]!) : null;
                u[k] = sizeX !== 0 ? (pos[k]!.x() - surface.getMinXBound()) / sizeX : 0;
                v[k] = sizeY !== 0 ? (pos[k]!.y() - surface.getMinYBound()) / sizeY : 0;
            }
            const face = pos[1]!.subtract(pos[0]!).crossProduct(pos[2]!.subtract(pos[0]!));

            if (face.length() < 1e-15) {
                continue;
            }
            for (let k = 0; k < 3; k++) {
                const nk = nor[k];
                if (nk === null || nk === undefined || !(nk.length() > 1e-12)) {
                    nor[k] = face;
                }
            }
            const n0 = nor[0]!;
            const n1 = nor[1]!;
            const n2 = nor[2]!;
            // The front side is the one the normals point to
            if (n0.add(n1).add(n2).dotProduct(face) >= 0) {
                builder.addTriangle(pos[0]!, n0, u[0]!, v[0]!, pos[1]!, n1, u[1]!, v[1]!, pos[2]!, n2, u[2]!, v[2]!);
            } else {
                builder.addTriangle(pos[2]!, n2, u[2]!, v[2]!, pos[1]!, n1, u[1]!, v[1]!, pos[0]!, n0, u[0]!, v[0]!);
            }
        }
        return builder.buildArrays();
    }

    public static parametricBiCubicPatchMeshKey(patch: ParametricBiCubicPatch): string {
        return (
            "parametricbicubicpatch/" +
            identityHashCode(patch) +
            "/" +
            patch.getType() +
            "/" +
            patch.getApproximationSteps() +
            "/" +
            patch.getGeometryMatrixX().hashCode() +
            "/" +
            patch.getGeometryMatrixY().hashCode() +
            "/" +
            patch.getGeometryMatrixZ().hashCode()
        );
    }

    /**
    @return the grid of `getApproximationSteps()` x `getApproximationSteps()`
    cells of the patch, visible from both sides
    */
    public static tessellateParametricBiCubicPatch(
        patch: ParametricBiCubicPatch,
        withTangentFrames: boolean,
    ): TriangleArrays {
        const steps = Math.max(1, patch.getApproximationSteps());
        const n = steps + 1;
        const points: Vector3Dd[][] = [];
        const normals: (Vector3Dd | null)[][] = [];

        for (let i = 0; i < n; i++) {
            const s = i / steps;
            const pointRow: Vector3Dd[] = [];
            const normalRow: (Vector3Dd | null)[] = [];

            for (let j = 0; j < n; j++) {
                const t = j / steps;
                pointRow.push(patch.evaluate(s, t));
                normalRow.push(patch.evaluateNormal(s, t));
            }
            points.push(pointRow);
            normals.push(normalRow);
        }

        const builder = new TriangleArrayBuilder(
            TriangleArrayBuilder.characteristicSize(patch.getMinMax()),
            withTangentFrames,
        );

        builder.setDoubleSided(true);
        for (let i = 0; i < steps; i++) {
            for (let j = 0; j < steps; j++) {
                GeometryTessellator.addPatchCell(builder, points, normals, i, j, steps);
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
    private static addPatchCell(
        builder: TriangleArrayBuilder,
        points: Vector3Dd[][],
        normals: (Vector3Dd | null)[][],
        i: number,
        j: number,
        steps: number,
    ): void {
        const p00 = points[i]![j]!;
        const p10 = points[i + 1]![j]!;
        const p11 = points[i + 1]![j + 1]!;
        const p01 = points[i]![j + 1]!;
        const face = p11.subtract(p00).crossProduct(p01.subtract(p10));

        if (!(face.length() > 1e-15)) {
            return;
        }
        const valid = GeometryTessellator.validNormal;
        const n00 = valid(normals[i]![j]!, face);
        const n10 = valid(normals[i + 1]![j]!, face);
        const n11 = valid(normals[i + 1]![j + 1]!, face);
        const n01 = valid(normals[i]![j + 1]!, face);
        const u0 = i / steps;
        const u1 = (i + 1) / steps;
        const v0 = j / steps;
        const v1 = (j + 1) / steps;
        const average = n00.add(n10).add(n11).add(n01);

        if (average.dotProduct(face) >= 0) {
            builder.addQuad(p00, n00, u0, v0, p10, n10, u1, v0, p11, n11, u1, v1, p01, n01, u0, v1);
        } else {
            builder.addQuad(p01, n01, u0, v1, p11, n11, u1, v1, p10, n10, u1, v0, p00, n00, u0, v0);
        }
    }

    private static validNormal(normal: Vector3Dd | null, fallback: Vector3Dd): Vector3Dd {
        if (normal === null || !(normal.length() > 1e-12)) {
            return fallback.normalized();
        }
        return normal;
    }

    public static subdividedBezierPatchMeshKey(patch: SubdividedBezierPatch): string {
        return "subdividedbezierpatch/" + identityHashCode(patch) + "/" + GeometryTessellator.BEZIER_TESSELLATION_STEPS;
    }

    /**
    @return the patch tessellated by `BezierPatchTessellator` in
    `BEZIER_TESSELLATION_STEPS` x `BEZIER_TESSELLATION_STEPS` steps, visible
    from both sides, or null if it can not be tessellated
    */
    public static tessellateSubdividedBezierPatch(
        patch: SubdividedBezierPatch,
        withTangentFrames: boolean,
    ): TriangleArrays | null {
        const steps = GeometryTessellator.BEZIER_TESSELLATION_STEPS;
        const mesh = BezierPatchTessellator.tessellate(patch, steps, steps);
        if (mesh === null) {
            return null;
        }
        return GeometryTessellator.tessellateTriangleMesh(mesh, true, withTangentFrames);
    }

    public static infinitePlaneMeshKey(plane: InfinitePlane): string {
        return (
            "infiniteplane/" + d(plane.getA()) + "/" + d(plane.getB()) + "/" + d(plane.getC()) + "/" + d(plane.getD())
        );
    }

    /**
    @return the point of the plane closest to the origin, two orthonormal
    directions (u, v) on it and its normal n, with (u, v, n) right handed
    */
    public static calculateInfinitePlaneFrame(plane: InfinitePlane): Vector3Dd[] {
        const n = plane.getNormal();
        const length = Math.sqrt(
            plane.getA() * plane.getA() + plane.getB() * plane.getB() + plane.getC() * plane.getC(),
        );
        // The plane is a x + b y + c z + d = 0; (a, b, c) may not be unitary
        const center = n.multiply(length > 0 ? -plane.getD() / length : 0);
        const reference = Math.abs(n.z()) < 0.9 ? new Vector3Dd(0, 0, 1) : new Vector3Dd(1, 0, 0);
        const u = reference.crossProduct(n).normalized();
        const v = n.crossProduct(u).normalized();

        return [center, u, v, n];
    }

    /**
    @return the bounding box (as given by `Geometry.getMinMax()`) of the
    square of side `INFINITE_PLANE_SIZE` shown for the plane, centered at its
    point closest to the origin
    */
    public static calculateInfinitePlaneShownMinMax(plane: InfinitePlane): Float64Array {
        const frame = GeometryTessellator.calculateInfinitePlaneFrame(plane);
        const minmax = new Float64Array([
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
            -Double.MAX_VALUE,
        ]);
        const h = GeometryTessellator.INFINITE_PLANE_SIZE / 2;

        for (let i = -1; i <= 1; i += 2) {
            for (let j = -1; j <= 1; j += 2) {
                const p = frame[0]!.add(frame[1]!.multiply(i * h)).add(frame[2]!.multiply(j * h));
                const c = [p.x(), p.y(), p.z()];

                for (let k = 0; k < 3; k++) {
                    minmax[k] = Math.min(minmax[k]!, c[k]!);
                    minmax[k + 3] = Math.max(minmax[k + 3]!, c[k]!);
                }
            }
        }
        return minmax;
    }

    /**
    @return the square shown for the plane, `INFINITE_PLANE_TILES` x
    `INFINITE_PLANE_TILES` quads, visible from both sides
    */
    public static tessellateInfinitePlane(plane: InfinitePlane, withTangentFrames: boolean): TriangleArrays {
        const G = GeometryTessellator;
        const frame = G.calculateInfinitePlaneFrame(plane);
        const center = frame[0]!;
        const u = frame[1]!;
        const v = frame[2]!;
        const n = frame[3]!;
        const tiles = G.INFINITE_PLANE_TILES;
        const h = G.INFINITE_PLANE_SIZE / 2;
        const step = G.INFINITE_PLANE_SIZE / tiles;
        const builder = new TriangleArrayBuilder(G.INFINITE_PLANE_SIZE, withTangentFrames);

        builder.setDoubleSided(true);
        for (let i = 0; i < tiles; i++) {
            const a0 = -h + i * step;
            const a1 = a0 + step;

            for (let j = 0; j < tiles; j++) {
                const b0 = -h + j * step;
                const b1 = b0 + step;

                // (u, v, n) is right handed: counterclockwise seen from n
                builder.addQuad(
                    center.add(u.multiply(a0)).add(v.multiply(b0)),
                    n,
                    i / tiles,
                    j / tiles,
                    center.add(u.multiply(a1)).add(v.multiply(b0)),
                    n,
                    (i + 1) / tiles,
                    j / tiles,
                    center.add(u.multiply(a1)).add(v.multiply(b1)),
                    n,
                    (i + 1) / tiles,
                    (j + 1) / tiles,
                    center.add(u.multiply(a0)).add(v.multiply(b1)),
                    n,
                    i / tiles,
                    (j + 1) / tiles,
                );
            }
        }
        return builder.buildArrays();
    }
}
