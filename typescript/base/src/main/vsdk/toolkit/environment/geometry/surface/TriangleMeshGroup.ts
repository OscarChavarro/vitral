import { Surface } from "./Surface.js";
import type { ArrayAllocator } from "../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../common/memoryManagement/HeapArrayAllocator.js";
import { RaytraceStatistics } from "../../../mathCore/statistics/RaytraceStatistics.js";
import { GeometryBounds } from "../element/GeometryBounds.js";
import type { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { Double } from "../../../../../java/lang/Double.js";
import { BinnedSahHierarchy } from "../boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { TriangleAccelerationStructure } from "../boundingVolumeHierarchy/TriangleAccelerationStructure.js";
import { TriangleMeshAccelerationMethod } from "../boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
import { RayQueryWorkspace } from "../RayQueryWorkspace.js";
import { BinnedSahTraversalWorkspace } from "../boundingVolumeHierarchy/BinnedSahTraversalWorkspace.js";
import type { TriangleMesh } from "./TriangleMesh.js";

/**
Group of triangle meshes. Java's `ArrayList<TriangleMesh> meshes` is an
array here; `getMeshAt` checks the index as `ArrayList.get` does.
*/
export class TriangleMeshGroup extends Surface<Ray, RayHit> {
    private meshes: TriangleMesh[];

    // Top level ray acceleration over the meshes (the TLAS role of the
    // Vulkan raytracer), see prepareAccelerationStructures. Valid while
    // preparedMeshCount == meshes.size(); -1 when there is none.
    private meshHierarchy: BinnedSahHierarchy;
    // Allocates the arrays of the mesh hierarchy (null: the heap)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this object
    private arrayAllocatorRef: ArrayAllocator | null = null;
    private preparedMeshCount: number;
    private readonly preparedBounds: number[] = [0, 0, 0, 0, 0, 0];

    public constructor();
    public constructor(meshes: TriangleMesh[]);
    public constructor(group: TriangleMeshGroup);
    public constructor(a?: TriangleMesh[] | TriangleMeshGroup) {
        super();
        if (a === undefined) {
            this.meshes = [];
            this.meshHierarchy = new BinnedSahHierarchy();
            this.preparedMeshCount = -1;
        } else if (a instanceof TriangleMeshGroup) {
            /// BORROW: parameter `a`; valid in this function
            const groupRef: TriangleMeshGroup = a;
            this.meshes = groupRef.getMeshes();
            this.meshHierarchy = new BinnedSahHierarchy(groupRef.meshHierarchy);
            this.arrayAllocatorRef = groupRef.arrayAllocatorRef;
            this.preparedMeshCount = groupRef.preparedMeshCount;
            for (let i = 0; i < 6; i++) this.preparedBounds[i] = groupRef.preparedBounds[i]!;
        } else {
            this.meshes = a;
            this.meshHierarchy = new BinnedSahHierarchy();
            this.preparedMeshCount = -1;
        }
    }

    public getMeshes(): TriangleMesh[] {
        return this.meshes;
    }

    /** The allocator of the arrays of the mesh hierarchy built from now on
    (each mesh has its own, `TriangleMesh.setArrayAllocator`) */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef`
    public setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void {
        this.arrayAllocatorRef = inArrayAllocatorRef;
    }

    /** @return the allocator of the group, `HeapArrayAllocator` by default */
    /// BORROW (return): attribute `arrayAllocatorRef`, result of `HeapArrayAllocator.getInstance`
    public getArrayAllocator(): ArrayAllocator {
        return this.arrayAllocatorRef !== null ? this.arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    /**
    Bytes of the group: its meshes, the hierarchy over them and its fixed
    fields
    @return size in bytes
    */
    public override getSizeInBytes(): number {
        let size =
            this.meshHierarchy.getSizeInBytes() +
            TriangleMeshGroup.LONG_SIZE_IN_BYTES +
            6 * TriangleMeshGroup.DOUBLE_SIZE_IN_BYTES +
            4 * TriangleMeshGroup.POINTER_SIZE_IN_BYTES;
        for (let i = 0; i < this.meshes.length; i++) {
            size += TriangleMeshGroup.POINTER_SIZE_IN_BYTES + this.meshes[i]!.getSizeInBytes();
        }
        return size;
    }

    /**
    `TriangleMesh.prepareAccelerationStructure` on every mesh and, unless
    the method is `BRUTE_FORCE`, a `BinnedSahHierarchy` ([WALD2007]) over the
    mesh boxes, so a ray visits the meshes nearest first instead of all of
    them. Single threaded and idempotent: a second call with the same method
    and unchanged meshes only reads. The hit does not depend on the method.
    `setMeshes` / `addMesh` drop the top level; changes made to the meshes
    through `getMeshes` / `getMeshAt` require calling this method again.
    @param method acceleration method to use
    */
    public prepareAccelerationStructures(method: TriangleMeshAccelerationMethod): void {
        let changed = false;
        for (let i = 0; i < this.meshes.length; i++) {
            /// BORROW: result of `TriangleMesh.getAccelerationStructure`; valid in this function
            const beforeRef: TriangleAccelerationStructure | null = this.meshes[i]!.getAccelerationStructure();
            this.meshes[i]!.prepareAccelerationStructure(method);
            if (this.meshes[i]!.getAccelerationStructure() !== beforeRef) changed = true;
        }
        if (method === TriangleMeshAccelerationMethod.BRUTE_FORCE) {
            if (this.preparedMeshCount !== -1) this.preparedMeshCount = -1;
            return;
        }
        // Nothing written when already prepared: safe from tracing threads.
        if (!changed && this.preparedMeshCount === this.meshes.length) return;
        this.buildMeshHierarchy();
    }

    private buildMeshHierarchy(): void {
        this.preparedMeshCount = -1;
        const bounds: number[] = [0, 0, 0, 0, 0, 0];
        if (!this.getPreparedMinMax(bounds)) return; // some mesh has no structure
        // [WALD2007] top level: one padded box per mesh, from its cached bounds.
        const boxes = new ArrayList<number>(6 * (this.meshes.length > 0 ? this.meshes.length : 1));
        for (let i = 0; i < this.meshes.length; i++) {
            const mm: number[] = [0, 0, 0, 0, 0, 0];
            this.meshes[i]!.getPreparedMinMax(mm);
            const lo: number[] = [mm[0]!, mm[1]!, mm[2]!];
            const hi: number[] = [mm[3]!, mm[4]!, mm[5]!];
            TriangleAccelerationStructure.padBox(lo, hi);
            for (let k = 0; k < 3; k++) boxes.add(lo[k]!);
            for (let k = 0; k < 3; k++) boxes.add(hi[k]!);
        }
        this.meshHierarchy.setArrayAllocator(this.getArrayAllocator());
        this.meshHierarchy.build(boxes);
        for (let k = 0; k < 6; k++) this.preparedBounds[k] = bounds[k]!;
        this.preparedMeshCount = this.meshes.length;
    }

    /**
    @return top level hierarchy over the meshes, or null when not prepared
    */
    /// BORROW (return): attribute `meshHierarchy`
    public getMeshHierarchy(): BinnedSahHierarchy | null {
        return this.preparedMeshCount === this.meshes.length ? this.meshHierarchy : null;
    }

    /**
    `getMinMax` from the prepared structures, when every mesh has one.
    @param outMinMaxRef six values array to fill
    @return true when `outMinMaxRef` was written
    */
    /// BORROW: `outMinMaxRef`: valid during the call
    public getPreparedMinMax(outMinMaxRef: number[] | Float64Array): boolean {
        if (this.preparedMeshCount >= 0 && this.preparedMeshCount === this.meshes.length) {
            for (let k = 0; k < 6; k++) outMinMaxRef[k] = this.preparedBounds[k]!;
            return true;
        }
        // Same combination as computeMinMaxPositions, from cached mesh bounds.
        if (this.meshes.length === 0) return false;
        let minX = 0,
            minY = 0,
            minZ = 0,
            maxX = 0,
            maxY = 0,
            maxZ = 0;
        const mm: number[] = [0, 0, 0, 0, 0, 0];
        for (let i = 0; i < this.meshes.length; i++) {
            if (!this.meshes[i]!.getPreparedMinMax(mm)) return false;
            if (i === 0) {
                minX = mm[0]!;
                minY = mm[1]!;
                minZ = mm[2]!;
                maxX = mm[3]!;
                maxY = mm[4]!;
                maxZ = mm[5]!;
            }
            if (mm[0]! < minX) minX = mm[0]!;
            if (mm[1]! < minY) minY = mm[1]!;
            if (mm[2]! < minZ) minZ = mm[2]!;
            if (mm[3]! > maxX) maxX = mm[3]!;
            if (mm[4]! > maxY) maxY = mm[4]!;
            if (mm[5]! > maxZ) maxZ = mm[5]!;
        }
        outMinMaxRef[0] = minX;
        outMinMaxRef[1] = minY;
        outMinMaxRef[2] = minZ;
        outMinMaxRef[3] = maxX;
        outMinMaxRef[4] = maxY;
        outMinMaxRef[5] = maxZ;
        return true;
    }

    public setMeshes(meshes: TriangleMesh[]): void {
        this.meshes = meshes;
        this.preparedMeshCount = -1;
    }

    public addMesh(mesh: TriangleMesh): void {
        this.meshes.push(mesh);
        this.preparedMeshCount = -1;
    }

    public getMeshAt(index: number): TriangleMesh {
        if (index < 0 || index >= this.meshes.length) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for length " + this.meshes.length);
        }
        return this.meshes[index]!;
    }

    public override getBounds(result: GeometryBounds): void {
        result.setEmpty();
        for (let i = 0; i < this.meshes.length; i++) {
            const meshBounds = new GeometryBounds();
            this.meshes[i]!.getBounds(meshBounds);
            result.assign(result.enclosing(meshBounds));
        }
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller owns it
    public override getMinMax(): number[] {
        return this.computeMinMaxPositions();
    }

    /**
    Kept for source and binary compatibility. MinMax values are calculated
    without storing state by getMinMax().
    */
    public calculateMinMaxPositions(): void {
        this.computeMinMaxPositions();
    }

    /// OWN (return): new object; the caller owns it
    private computeMinMaxPositions(): number[] {
        /// OWN: returned to the caller
        const minMax: number[] = [0, 0, 0, 0, 0, 0];
        let first = true;
        let minX = Double.MAX_VALUE,
            minY = Double.MAX_VALUE,
            minZ = Double.MAX_VALUE;
        let maxX = -Double.MAX_VALUE,
            maxY = -Double.MAX_VALUE,
            maxZ = -Double.MAX_VALUE;

        for (let i = 0; i < this.meshes.length; i++) {
            const minmaxMesh = this.meshes[i]!.getMinMax();
            const x = minmaxMesh[0]!;
            const y = minmaxMesh[1]!;
            const z = minmaxMesh[2]!;
            const X = minmaxMesh[3]!;
            const Y = minmaxMesh[4]!;
            const Z = minmaxMesh[5]!;
            if (first) {
                minX = x;
                maxX = X;
                minY = y;
                maxY = Y;
                minZ = z;
                maxZ = Z;
                first = false;
            }
            if (x < minX) {
                minX = x;
            }
            if (y < minY) {
                minY = y;
            }
            if (z < minZ) {
                minZ = z;
            }
            if (X > maxX) {
                maxX = X;
            }
            if (Y > maxY) {
                maxY = Y;
            }
            if (Z > maxZ) {
                maxZ = Z;
            }
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = minZ;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = maxZ;
        return minMax;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit. Java overloads
    `doIntersectionFirstHit(Ray inOut_Ray)`, `doIntersectionFirstHit(Ray,
    RayHit)` and `doIntersectionFirstHit(Ray, RayHit, RayQueryWorkspace)`
    (the workspace, scratch of the calling thread, or null for a temporary
    one).
    */
    /// OWN (return): new object; the caller owns it
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef`
    public override doIntersectionFirstHit(
        inRay: Ray,
        outHitRef: RayHit | null,
        workspaceRef?: RayQueryWorkspace | null,
    ): boolean;
    public override doIntersectionFirstHit(
        inRay: Ray,
        outHitRef?: RayHit | null,
        workspaceRef?: RayQueryWorkspace | null,
    ): Ray | null | boolean {
        if (outHitRef === undefined) {
            const hit = new RayHit(RayHit.DETAIL_NONE, true);
            if (this.doIntersectionFirstHit(inRay, hit)) {
                return hit.getRay();
            }
            return null;
        }
        /// BORROW: parameter `workspaceRef`; valid in this function
        const scratchRef = workspaceRef ?? new RayQueryWorkspace();
        const closest = scratchRef.getMeshGroupClosestHit();
        closest.reset(this.meshes, inRay, scratchRef);
        const minT: number[] = [1e308];
        let traversed = false;
        if (this.preparedMeshCount >= 0 && this.preparedMeshCount === this.meshes.length) {
            traversed = this.meshHierarchy.traverseClosest(
                inRay,
                closest,
                minT,
                scratchRef.getBinnedSah(),
                BinnedSahTraversalWorkspace.MESH_LEVEL,
            );
            if (!traversed) closest.clearBest(); // stack overflow: linear loop below
        }
        if (!traversed) {
            minT[0] = 1e308;
            for (let i = 0; i < this.meshes.length; i++) closest.visit(i, minT);
        }
        if (!workspaceRef) {
            // The counts of a temporary workspace reach the totals now
            RaytraceStatistics.merge(scratchRef.getStatistics());
        }

        if (!closest.hasBestHit()) {
            if (outHitRef !== null) {
                outHitRef.setMeshIndex(-1);
                outHitRef.setTriangleIndex(-1);
            }
            return false;
        }

        if (outHitRef !== null) {
            outHitRef.clone(closest.getBestHit());
            outHitRef.setMeshIndex(closest.getBestMesh());
            outHitRef.setTriangleIndex(closest.getBestTriangle());
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    */
    /// BORROW: `outDataRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outDataRef: RayHit): void {
        if ((outDataRef as RayHit | null) === null) {
            return;
        }
        // The mesh of the first-hit query, when outData carries it: only that
        // mesh is asked (TriangleMesh.doExtraInformation then tests only the
        // triangle), as the closest hit visitor would have filled it
        const mesh = outDataRef.getMeshIndex();
        if (mesh >= 0 && mesh < this.meshes.length) {
            const meshHit = new RayHit();
            meshHit.setTriangleIndex(outDataRef.getTriangleIndex());
            this.meshes[mesh]!.doExtraInformation(inRay, inT, meshHit);
            if (meshHit.getRay() !== null && meshHit.getTriangleIndex() >= 0) {
                outDataRef.clone(meshHit);
                outDataRef.setMeshIndex(mesh);
                return;
            }
        }
        this.doIntersectionFirstHit(inRay.withT(inT), outDataRef);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest.
    \todo  Check efficiency for this implementation. Note that for the
    special application of volume rendering generation, it is better
    to provide another method, to add voxels after a path following
    over the line.
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    public override doContainmentTest(p: Vector3Dd, distanceTolerance: number): number {
        /// BORROW: element of `meshes`; valid in this function
        let meshRef: TriangleMesh;
        let status: number;
        let i: number;

        // Chain of responsability behavior design pattern with TriangleMesh
        for (i = 0; i < this.meshes.length; i++) {
            meshRef = this.meshes[i]!;
            status = meshRef.doContainmentTest(p, distanceTolerance);
            if (status !== TriangleMeshGroup.OUTSIDE) {
                return status;
            }
        }
        return TriangleMeshGroup.OUTSIDE;
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human readable report from current mesh group
    */
    public override toString(): string {
        return "TriangleMeshGroup < #Mesh: " + this.meshes.length + " >";
    }

    /// OWN (return): new object, as in the other surfaces; the caller owns it
    public exportToTriangleMeshGroup(): TriangleMeshGroup {
        return new TriangleMeshGroup(this);
    }
}
