import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { PlanarFace } from "../../../../../environment/geometry/element/PlanarFace.js";
import type { GalerkinFaceTable } from "../../hierarchicalModel/GalerkinFaceTable.js";
import type { ClusterNode } from "../clustering/ClusterNode.js";
import type { DiscontinuitySegment } from "../discontinuities/DiscontinuitySegment.js";
import { DiscontinuityTable } from "../discontinuities/DiscontinuityTable.js";
import { PatchFrame } from "../geometry/PatchFrame.js";
import { PlanarPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";
import type { LocalMesh } from "../reconstruction/LocalMesh.js";
import { TriangleElement } from "./TriangleElement.js";

/**
The element trees of one patch (a face of the GalerkinFaceTable of the
solve, here called a patch): its face, the index of its twin face, the
identifier of its material (two patches share a material when their
identifiers are equal), its frame, its outline in the frame
(counter clockwise), its diffuse reflectance and self-emitted radiance, one
root triangle (triangle patch) or two (quadrilateral patch, split along its
shorter diagonal), its source level and source polygon, and its
discontinuities. Owns the roots and the discontinuities. The source data and
the discontinuities are set before the solve, each by the task that owns
the patch.
*/
export class PatchMesh {
    private static readonly MAXIMUM_ROOTS = 2;
    private static readonly RELATIVE_TOLERANCE = 1.0e-7;

    private readonly face: PlanarFace;
    private readonly faceIndex: number;
    private readonly twinFaceIndex: number; // -1: no twin
    private readonly materialId: number; // -1: no material
    private readonly index: number;
    private readonly frame: PatchFrame;
    private readonly reflectance: ColorRgb;
    private readonly selfEmittedRadiance: ColorRgb;
    /// OWN: created in the constructor; released with this object
    private readonly roots: TriangleElement[];
    private readonly numberOfRoots: number;
    private readonly outline: Vector2Dd[];
    private readonly size: number; // Largest distance between two vertices
    private sourceLevel: number; // 0: not a source
    private directlyLit: boolean; // Scratch of the level computation
    private sourcePolygonIndex: number; // -1: not a source
    private readonly discontinuities: DiscontinuityTable;
    /// OWN: part of this object until `PatchMesh.setLocalMesh`
    private localMesh: LocalMesh | null; // Owned; null without a local pass
    /// ARENA: node of the `ClusterHierarchy` of the solver; null once the node is released
    private clusterNodeRef: ClusterNode | null; // Borrowed from the solver's hierarchy

    /**
    @param faces the face table of the solve
    @param inFaceIndex the face of the patch in the table
    @param inMaterialId identifier of the material of the patch, -1 for none
    @param inIndex position of the patch in the method's patch table
    @param nextElementIdRef id of the next element (a one element array); advanced
    by the roots created
    */
    /// BORROW: `nextElementIdRef`: valid during the call
    public constructor(
        faces: GalerkinFaceTable,
        inFaceIndex: number,
        inMaterialId: number,
        inIndex: number,
        nextElementIdRef: number[],
    ) {
        this.face = faces.getFace(inFaceIndex);
        this.faceIndex = inFaceIndex;
        this.twinFaceIndex = faces.getTwin(inFaceIndex);
        this.materialId = inMaterialId;
        this.index = inIndex;
        this.frame = new PatchFrame(faces.getFace(inFaceIndex));
        this.reflectance = faces.getRd(inFaceIndex);
        this.sourceLevel = 0;
        this.directlyLit = false;
        this.sourcePolygonIndex = -1;
        this.discontinuities = new DiscontinuityTable();
        this.localMesh = null;
        this.clusterNodeRef = null;
        // The face table keeps the emittance of the light sources (in units of power per area)
        this.selfEmittedRadiance = faces.isLightSource(this.faceIndex)
            ? faces.getEd(this.faceIndex).scaleInverse(Math.PI)
            : new ColorRgb();

        const p: Vector2Dd[] = [];
        this.outline = [];
        const n = this.face.getNumberOfVertices();
        for (let i = 0; i < n && i < 4; i++) {
            p.push(this.frame.toPlane(this.face.getPosition(i)));
            this.outline.push(p[i]!);
        }
        PlanarPolygonClipper.makeCounterClockwise(this.outline);
        let size = 0.0;
        for (let i = 0; i < n && i < 4; i++) {
            for (let j = i + 1; j < n && j < 4; j++) {
                const d = p[j]!.subtract(p[i]!).length();
                size = d > size ? d : size;
            }
        }
        this.size = size;
        this.roots = [];
        const nextId = (): number => {
            const id = nextElementIdRef[0]!;
            nextElementIdRef[0] = id + 1;
            return id;
        };
        if (n === 3) {
            this.roots.push(new TriangleElement(nextId(), this, null, p[0]!, p[1]!, p[2]!));
            this.numberOfRoots = 1;
        } else {
            // Shorter diagonal
            if (p[2]!.subtract(p[0]!).lengthSquared() <= p[3]!.subtract(p[1]!).lengthSquared()) {
                this.roots.push(new TriangleElement(nextId(), this, null, p[0]!, p[1]!, p[2]!));
                this.roots.push(new TriangleElement(nextId(), this, null, p[0]!, p[2]!, p[3]!));
            } else {
                this.roots.push(new TriangleElement(nextId(), this, null, p[0]!, p[1]!, p[3]!));
                this.roots.push(new TriangleElement(nextId(), this, null, p[1]!, p[2]!, p[3]!));
            }
            this.numberOfRoots = PatchMesh.MAXIMUM_ROOTS;
        }
        for (let i = 0; i < this.numberOfRoots; i++) {
            this.roots[i]!.setRadiance(this.selfEmittedRadiance);
        }
    }

    public getFace(): PlanarFace {
        return this.face;
    }

    public getFaceIndex(): number {
        return this.faceIndex;
    }

    /** The face index of the twin of the patch, -1 when it has none */
    public getTwinFaceIndex(): number {
        return this.twinFaceIndex;
    }

    public getMaterialId(): number {
        return this.materialId;
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public getClusterNode(): ClusterNode | null {
        return this.clusterNodeRef;
    }

    /// ARENA: `nodeRef`: node of the `ClusterHierarchy` of the solver; released with the hierarchy
    public setClusterNode(nodeRef: ClusterNode | null): void {
        this.clusterNodeRef = nodeRef;
    }

    public getIndex(): number {
        return this.index;
    }

    public getFrame(): PatchFrame {
        return this.frame;
    }

    public getReflectance(): ColorRgb {
        return this.reflectance;
    }

    public getSelfEmittedRadiance(): ColorRgb {
        return this.selfEmittedRadiance;
    }

    public getNumberOfRoots(): number {
        return this.numberOfRoots;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public getRoot(i: number): TriangleElement {
        return this.roots[i]!;
    }

    /** The leaf at the point of the frame, the nearest root's when the point is outside by rounding */
    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    public leafAt(point: Vector2Dd): TriangleElement {
        const tolerance = this.face.getTolerance();
        for (let i = 0; i < this.numberOfRoots; i++) {
            /// BORROW: result of `TriangleElement.leafAt`; valid in this function
            const leafRef = this.roots[i]!.leafAt(point, tolerance);
            if (leafRef !== null) {
                return leafRef;
            }
        }
        // Outside by rounding: retry with a wider tolerance, then give the first root's leaf
        for (let i = 0; i < this.numberOfRoots; i++) {
            /// BORROW: result of `TriangleElement.leafAt`; valid in this function
            const leafRef = this.roots[i]!.leafAt(point, 1.0e3 * tolerance);
            if (leafRef !== null) {
                return leafRef;
            }
        }
        /// BORROW: element of `roots`, result of `TriangleElement.getChild`; valid in this function
        let elementRef = this.roots[0]!;
        while (!elementRef.isLeaf()) {
            elementRef = elementRef.getChild(0);
        }
        return elementRef;
    }

    public getOutline(): readonly Vector2Dd[] {
        return this.outline;
    }

    public getSize(): number {
        return this.size;
    }

    public getSourceLevel(): number {
        return this.sourceLevel;
    }

    public setSourceLevel(level: number): void {
        this.sourceLevel = level;
    }

    public isDirectlyLit(): boolean {
        return this.directlyLit;
    }

    public setDirectlyLit(value: boolean): void {
        this.directlyLit = value;
    }

    public getSourcePolygonIndex(): number {
        return this.sourcePolygonIndex;
    }

    public setSourcePolygonIndex(index: number): void {
        this.sourcePolygonIndex = index;
    }

    public getDiscontinuities(): DiscontinuityTable {
        return this.discontinuities;
    }

    /// BORROW (return): attribute `discontinuities`
    public getDiscontinuitiesForUpdate(): DiscontinuityTable {
        return this.discontinuities;
    }

    /** Length tolerance in the frame of the patch, relative to its size */
    public getLengthTolerance(): number {
        return PatchMesh.RELATIVE_TOLERANCE * this.size;
    }

    /** Gives every root element the segments of the patch that cross it */
    public assignSegmentsToRoots(): void {
        const segments: DiscontinuitySegment[] = [];
        for (let i = 0; i < this.discontinuities.getNumberOfSegments(); i++) {
            segments.push(this.discontinuities.getSegment(i));
        }
        for (let i = 0; i < this.numberOfRoots; i++) {
            this.roots[i]!.setSegments(segments, this.getLengthTolerance());
        }
    }

    /** The local pass of the last iteration, or null */
    /// BORROW (return): attribute `localMesh`
    public getLocalMesh(): LocalMesh | null {
        return this.localMesh;
    }

    /// BORROW (return): attribute `localMesh`
    public getLocalMeshForUpdate(): LocalMesh | null {
        return this.localMesh;
    }

    /** Replaces the local mesh (taking it) */
    /// OWN: `value`: ownership passes to `localMesh`; held until it is replaced or released with it
    public setLocalMesh(value: LocalMesh | null): void {
        this.localMesh = value;
    }
}
