//= References:                                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

// Java classes
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Collections } from "../../../../java/util/Collections.js";

// VitralSDK classes
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "../../environment/geometry/element/Ray.js";
import type { Intersection } from "../../environment/geometry/element/Intersection.js";
import { Triangle } from "../../environment/geometry/element/Triangle.js";
import { Camera } from "../../environment/camera/Camera.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import type { Geometry } from "../../environment/geometry/Geometry.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { Volume } from "../../environment/geometry/volume/Volume.js";
import { PolyhedralBoundedSolid } from "../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import type { Calligraphic3DBuffer } from "../../media/calligraphic/Calligraphic3DBuffer.js";
import type { List } from "../../../../java/util/List.js";
import { ClipSpaceLineProjector } from "../ClipSpaceLineProjector.js";
import { RenderingElement } from "../RenderingElement.js";

/**
Package-private in Java (`class _AppelEdgeSegment` at the top of
`HiddenLineRenderer.java`); exported from this module only so that the
symbol stays traceable, and not re-exported by the package barrel.
*/
export class _AppelEdgeSegment extends RenderingElement {
    /// Distance from start to end with respect to line parameter
    private lineParameter = 0.0;
    /// Change in quantitative invisibility when the edge crosses this boundary,
    /// computed at detection from Appel's image-space side rule. Coincident
    /// crossings are merged by SUMMING their deltaQI so none is lost. 0 for the
    /// synthetic t=0 / t=1 bounds.
    private deltaQI = 0;

    public getLineParameter(): number {
        return this.lineParameter;
    }

    public setLineParameter(value: number): void {
        this.lineParameter = value;
    }

    public getDeltaQI(): number {
        return this.deltaQI;
    }

    public setDeltaQI(value: number): void {
        this.deltaQI = value;
    }

    /// BORROW: `otherRef`: valid during the call
    public compareTo(otherRef: _AppelEdgeSegment): number {
        if (this.lineParameter < otherRef.lineParameter - VSDK.EPSILON) return -1;
        else if (this.lineParameter > otherRef.lineParameter + VSDK.EPSILON) return 1;
        return 0;
    }
}

/**
Package-private in Java (`class _AppelEdgeCache` in `HiddenLineRenderer.java`);
exported from this module only for traceability, as `_AppelEdgeSegment` is.
*/
export class _AppelEdgeCache extends RenderingElement {
    public static readonly HIDDEN_LINE = 0;
    public static readonly VISIBLE_LINE = 1;
    public static readonly CONTOUR_LINE = 2;

    private edgeType = 0;
    /// True if current line starts on the end of a previous one in the same
    /// solid and with the same quantitative invisibility. When this happens,
    /// quantitative invisibility can be acumulated in the edge sequence,
    /// otherwise must be calculated.
    private onSequence = false;
    private start: Vector3Dd = null as unknown as Vector3Dd;
    private end: Vector3Dd = null as unknown as Vector3Dd;
    /// direction = end - start
    private direction: Vector3Dd = null as unknown as Vector3Dd;
    /// BORROW: body of the scene of the caller; must outlive the rendering
    private ownerBodyRef: SimpleBody | null = null;
    /// `visibleEdgeForContourLineRef` contains an explicit reference to the
    /// planar surface marked as "S" on figure [APPE1967].5.
    /// ARENA: face of the B-rep solid of its body; released with the solid
    private visibleEdgeForContourLineRef: _PolyhedralBoundedSolidFace | null = null;
    /// BORROW: body of the scene of the caller; must outlive the rendering
    private visibleEdgeBodyRef: SimpleBody | null = null;
    /// ARENA: face of the B-rep solid of its body; released with the solid
    private leftFaceRef: _PolyhedralBoundedSolidFace | null = null;
    /// ARENA: face of the B-rep solid of its body; released with the solid
    private rightFaceRef: _PolyhedralBoundedSolidFace | null = null;
    private edgeIndex = 0;
    /// Position of the edge in the edge cache of its rendering: unlike
    /// `edgeIndex`, which counts the edges of one body, it is unique in the
    /// rendering, and the edge blocks of `ParallelHiddenLineRenderer` are
    /// ranges of it
    private ordinal = 0;

    public setStart(s: Vector3Dd): void {
        this.start = new Vector3Dd(s);
    }

    public setEnd(e: Vector3Dd): void {
        this.end = new Vector3Dd(e);
    }

    public getEdgeType(): number {
        return this.edgeType;
    }

    public setEdgeType(value: number): void {
        this.edgeType = value;
    }

    public isOnSequence(): boolean {
        return this.onSequence;
    }

    public setOnSequence(value: boolean): void {
        this.onSequence = value;
    }

    public getStart(): Vector3Dd {
        return this.start;
    }

    public getEnd(): Vector3Dd {
        return this.end;
    }

    public getDirection(): Vector3Dd {
        return this.direction;
    }

    public setDirection(value: Vector3Dd): void {
        this.direction = value;
    }

    /// BORROW (return): attribute `ownerBodyRef`
    public getOwnerBody(): SimpleBody | null {
        return this.ownerBodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `ownerBodyRef`
    public setOwnerBody(valueRef: SimpleBody | null): void {
        this.ownerBodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid
    public getVisibleEdgeForContourLine(): _PolyhedralBoundedSolidFace | null {
        return this.visibleEdgeForContourLineRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid
    public setVisibleEdgeForContourLine(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.visibleEdgeForContourLineRef = valueRef;
    }

    /// BORROW (return): attribute `visibleEdgeBodyRef`
    public getVisibleEdgeBody(): SimpleBody | null {
        return this.visibleEdgeBodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `visibleEdgeBodyRef`
    public setVisibleEdgeBody(valueRef: SimpleBody | null): void {
        this.visibleEdgeBodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid
    public getLeftFace(): _PolyhedralBoundedSolidFace | null {
        return this.leftFaceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid
    public setLeftFace(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.leftFaceRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid
    public getRightFace(): _PolyhedralBoundedSolidFace | null {
        return this.rightFaceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid
    public setRightFace(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.rightFaceRef = valueRef;
    }

    public getEdgeIndex(): number {
        return this.edgeIndex;
    }

    public setEdgeIndex(value: number): void {
        this.edgeIndex = value;
    }

    public getOrdinal(): number {
        return this.ordinal;
    }

    public setOrdinal(value: number): void {
        this.ordinal = value;
    }
}

/**
What one rendering of the Appel algorithm prepares before processing its
edges (a "render generation"): the bodies with a boundary representation,
the edge cache and the contour cache, the camera and its projection. Once
prepared, the edges only read it, so disjoint ranges of edges may be
processed over one generation (see `ParallelHiddenLineRenderer`).

Package-private in Java; exported from this module only for the parallel
renderer and its workers, and not re-exported by the package barrel.
*/
export class _AppelRenderGeneration extends RenderingElement {
    private readonly solids: ArrayList<SimpleBody> = new ArrayList<SimpleBody>();
    /// BORROW: solids of the bodies of the scene of the caller; valid while this generation is used
    private readonly breps: ArrayList<PolyhedralBoundedSolid> = new ArrayList<PolyhedralBoundedSolid>();
    /// The edges, in the order of their `ordinal`
    /// OWN: elements are part of this object; released with it
    private readonly cache: ArrayList<_AppelEdgeCache> = new ArrayList<_AppelEdgeCache>();
    /// ARENA: edges of `cache` that are contours; released with `cache`
    private readonly contourCache: ArrayList<_AppelEdgeCache> = new ArrayList<_AppelEdgeCache>();
    /// BORROW: camera of the caller; must stay unchanged while this generation is used
    private cameraRef: Camera = null as unknown as Camera;
    /// Projection of `cameraRef`, computed once for every segment
    /// OWN: part of this object; released with it
    private projector: ClipSpaceLineProjector = null as unknown as ClipSpaceLineProjector;
    private collectDiagnostics = false;
    /// `HiddenLineRenderer.debugEdgeIndex` when the generation was prepared
    private debugEdgeIndex = -1;
    /// False when a body has a geometry other than a `PolyhedralBoundedSolid`
    /// (i.e. a `Box`, whose quantitative invisibility is not answered by its
    /// exported boundary representation)
    private onlyPolyhedralBoundedSolids = true;

    public getSolids(): ArrayList<SimpleBody> {
        return this.solids;
    }

    public getBreps(): ArrayList<PolyhedralBoundedSolid> {
        return this.breps;
    }

    public getCache(): ArrayList<_AppelEdgeCache> {
        return this.cache;
    }

    public getContourCache(): ArrayList<_AppelEdgeCache> {
        return this.contourCache;
    }

    /// BORROW (return): attribute `cameraRef`
    public getCamera(): Camera {
        return this.cameraRef;
    }

    /// BORROW: `valueRef`: kept in attribute `cameraRef`
    public setCamera(valueRef: Camera): void {
        this.cameraRef = valueRef;
    }

    /// BORROW (return): attribute `projector`
    public getProjector(): ClipSpaceLineProjector {
        return this.projector;
    }

    /// OWN: `value`: ownership passes to `projector`; released with it
    public setProjector(value: ClipSpaceLineProjector): void {
        this.projector = value;
    }

    public isCollectDiagnostics(): boolean {
        return this.collectDiagnostics;
    }

    public setCollectDiagnostics(value: boolean): void {
        this.collectDiagnostics = value;
    }

    public getDebugEdgeIndex(): number {
        return this.debugEdgeIndex;
    }

    public setDebugEdgeIndex(value: number): void {
        this.debugEdgeIndex = value;
    }

    public isOnlyPolyhedralBoundedSolids(): boolean {
        return this.onlyPolyhedralBoundedSolids;
    }

    public setOnlyPolyhedralBoundedSolids(value: boolean): void {
        this.onlyPolyhedralBoundedSolids = value;
    }
}

/**
Where the processing of a range of edges reports its results: the three
sets of segments and, optionally, the diagnostics of each edge and the
messages of `HiddenLineRenderer.debugEdgeIndex`.

Package-private in Java; exported from this module only for the parallel
renderer and its workers.
*/
export class _AppelEdgeOutput extends RenderingElement {
    /// Diagnostics of each processed edge, in order, or null to not collect
    /// them
    /// BORROW: list of the caller or of a block, or null; must outlive this output
    private edgeDumpsRef: ArrayList<HiddenLineRenderer.AppelEdgeDump> | null = null;
    /// Messages of the edge `debugEdgeIndex`, in order, or null to print
    /// them right away
    /// BORROW: list of the caller or of a block, or null; must outlive this output
    private debugMessagesRef: ArrayList<string> | null = null;

    /// BORROW: `visibleContourLinesRef`, `visibleNonContourLinesRef`, `hiddenLinesRef`: line set of the caller or of a
    /// block; must outlive this output
    public constructor(
        private visibleContourLinesRef: Calligraphic2DBuffer,
        private visibleNonContourLinesRef: Calligraphic2DBuffer,
        private hiddenLinesRef: Calligraphic2DBuffer,
    ) {
        super();
    }

    /// BORROW (return): attribute `edgeDumpsRef`
    public getEdgeDumps(): ArrayList<HiddenLineRenderer.AppelEdgeDump> | null {
        return this.edgeDumpsRef;
    }

    /// BORROW: `valueRef`: kept in attribute `edgeDumpsRef`
    public setEdgeDumps(valueRef: ArrayList<HiddenLineRenderer.AppelEdgeDump> | null): void {
        this.edgeDumpsRef = valueRef;
    }

    /// BORROW (return): attribute `debugMessagesRef`
    public getDebugMessages(): ArrayList<string> | null {
        return this.debugMessagesRef;
    }

    /// BORROW: `valueRef`: kept in attribute `debugMessagesRef`
    public setDebugMessages(valueRef: ArrayList<string> | null): void {
        this.debugMessagesRef = valueRef;
    }

    /// BORROW (return): attribute `visibleContourLinesRef`
    public getVisibleContourLines(): Calligraphic2DBuffer {
        return this.visibleContourLinesRef;
    }

    /// BORROW (return): attribute `visibleNonContourLinesRef`
    public getVisibleNonContourLines(): Calligraphic2DBuffer {
        return this.visibleNonContourLinesRef;
    }

    /// BORROW (return): attribute `hiddenLinesRef`
    public getHiddenLines(): Calligraphic2DBuffer {
        return this.hiddenLinesRef;
    }
}

/**
Owners of the visibility-query caches of the solids
(`PolyhedralBoundedSolid.beginVisibilityQueries`), which belong to the
solids: a rendering that clears them (`endVisibilityQueries`) must not do it
while another one is still querying the same solid.

Port note: Java's renderings run on several threads, and one that needs a
solid taken by another one waits for it. A JavaScript rendering on one thread
runs from its beginning to its end without yielding (the workers of
`ParallelHiddenLineRenderer` query solids of their own), so a solid can only be
found taken by a rendering nested in another one: that is reported as an
`Error` instead of waiting forever.
*/
class _AppelQueryCacheOwners {
    private static readonly OWNERS: Map<PolyhedralBoundedSolid, object> = new Map<PolyhedralBoundedSolid, object>();

    private constructor() {}

    /** Takes the given solids for `ownerRef`. */
    /// BORROW: `ownerRef`: kept in attribute `ownerRef`
    public static acquire(solids: ArrayList<PolyhedralBoundedSolid>, ownerRef: object): void {
        for (let i = 0; i < solids.size(); i++) {
            const current: object | undefined = _AppelQueryCacheOwners.OWNERS.get(solids.get(i));
            if (current !== undefined && current !== ownerRef) {
                throw new Error("A rendering is already querying a solid of this rendering");
            }
        }
        for (let i = 0; i < solids.size(); i++) {
            _AppelQueryCacheOwners.OWNERS.set(solids.get(i), ownerRef);
        }
    }

    /// BORROW: `ownerRef`: valid during the call
    public static release(solids: ArrayList<PolyhedralBoundedSolid>, ownerRef: object): void {
        for (let i = 0; i < solids.size(); i++) {
            if (_AppelQueryCacheOwners.OWNERS.get(solids.get(i)) === ownerRef) {
                _AppelQueryCacheOwners.OWNERS.delete(solids.get(i));
            }
        }
    }

    /**
    @return true if a rendering is querying the given solid (its
    visibility-query caches are in use): it must not be edited until then
    */
    /// BORROW: `solidRef`: valid during the call
    public static isTaken(solidRef: PolyhedralBoundedSolid): boolean {
        return _AppelQueryCacheOwners.OWNERS.has(solidRef);
    }
}

/**
This class implements the Appel's algorithm for hidden line rendering. :)

Its methods run on the calling thread; `ParallelHiddenLineRenderer` does the
same work with workers, with the same results. Both prepare a "render
generation" (`prepareGeneration`) and process its edges with the same code
(`processEdgeRange`).

While a rendering runs, the visibility-query caches of its solids are in use
(see `PolyhedralBoundedSolid.beginVisibilityQueries`; `isQueryingSolid`).

Port of `vsdk.toolkit.render.hiddenLine.HiddenLineRenderer`. The edge cache,
the contour sweep-plane splitting, the coincident-boundary merge and the
per-sub-segment midpoint quantitative-invisibility classification are the Java
ones, statement by statement. Java's public nested dump records are the
members of the `HiddenLineRenderer` namespace below, and Java's
`String.format("%.5f", ...)` in the diagnostic log becomes `toFixed(5)`, which
only the `debugEdgeIndex` trace prints.
*/
export class HiddenLineRenderer extends RenderingElement {
    /// Diagnostic: when >= 0, processLineToBeDrawn logs the contour-crossing /
    /// segment-splitting decisions for the cached edge with this edgeIndex.
    private static debugEdgeIndex = -1;
    /// `edgeIndex` of the free lines, which are not edges of any solid
    private static readonly FREE_LINE_EDGE_INDEX = -2;

    public static getDebugEdgeIndex(): number {
        return HiddenLineRenderer.debugEdgeIndex;
    }

    public static setDebugEdgeIndex(value: number): void {
        HiddenLineRenderer.debugEdgeIndex = value;
    }

    /// BORROW: `outputRef`: valid during the call
    private static debugSplit(
        outputRef: _AppelEdgeOutput | null,
        debugEdge: number,
        edgeIndex: number,
        message: string,
    ): void {
        if (edgeIndex === debugEdge) {
            const line: string = "[AppelSplit e" + edgeIndex + "] " + message;
            if (outputRef !== null && outputRef.getDebugMessages() !== null) {
                outputRef.getDebugMessages()!.add(line);
            } else {
                console.log(line);
            }
        }
    }

    /// BORROW: `faceRef`, `cameraRef`: valid during the call
    public static isFaceVisibleFromCamera(faceRef: _PolyhedralBoundedSolidFace, cameraRef: Camera): number {
        const iv: Vector3Dd = new Vector3Dd(1, 0, 0);
        let viewingVector: Vector3Dd = cameraRef.getRotation().multiply(iv);
        const n: Vector3Dd = faceRef.getContainingPlane()!.getNormal().normalized();
        let dot: number;

        if (cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            viewingVector = viewingVector.normalized();
            dot = n.dotProduct(viewingVector);
            if (dot > VSDK.EPSILON) {
                return -1;
            } else if (dot < -VSDK.EPSILON) {
                return 1;
            } else {
                return 0;
            }
        }

        const cameraPosition: Vector3Dd = cameraRef.getPosition();
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop = faceRef.getBoundariesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
            /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this function
            const heStartRef: _PolyhedralBoundedSolidHalfEdge | null = heRef;

            do {
                heRef = heRef!.next();
                if (heRef === null) {
                    // Loop is not closed.
                    break;
                }
                const p: Vector3Dd = heRef.getStartingVertex().getPosition();
                const t: Vector3Dd = p.subtract(cameraPosition).multiply(-1).normalized();
                if (t.dotProduct(n) > 0.0) {
                    return 1;
                }
            } while (heRef !== heStartRef);
        }
        return -1;
    }

    /// BORROW: `bodyRef`: valid during the call
    private static transformToWorld(bodyRef: SimpleBody | null, localPoint: Vector3Dd): Vector3Dd {
        if (bodyRef === null) {
            return localPoint;
        }
        return bodyRef.getTransformationMatrix().multiply(localPoint);
    }

    /// BORROW: `bodyRef`: valid during the call
    private static transformToLocal(bodyRef: SimpleBody | null, worldPoint: Vector3Dd): Vector3Dd {
        if (bodyRef === null) {
            return worldPoint;
        }
        if (!bodyRef.supportsDecomposedPlacement()) {
            // An affine placement with a shear: it has no rotation nor scale
            const forward: Matrix4x4d[] = [new Matrix4x4d()];
            const inverse: Matrix4x4d[] = [new Matrix4x4d()];
            bodyRef.queryAffinePlacement(forward, inverse);
            return inverse[0]!.multiply(worldPoint);
        }

        const translatedPoint: Vector3Dd = worldPoint.subtract(bodyRef.getPosition());
        const rotatedPoint: Vector3Dd = bodyRef.getRotationInverse().multiply(translatedPoint);
        const scale: Vector3Dd = bodyRef.getScale();

        return new Vector3Dd(
            Math.abs(scale.x()) > VSDK.EPSILON ? rotatedPoint.x() / scale.x() : 0.0,
            Math.abs(scale.y()) > VSDK.EPSILON ? rotatedPoint.y() / scale.y() : 0.0,
            Math.abs(scale.z()) > VSDK.EPSILON ? rotatedPoint.z() / scale.z() : 0.0,
        );
    }

    /**
    World-space containing plane of a face, with a reliably OUTWARD normal.

    The orientation is taken from the face's maintained plane
    (`getContainingPlane()`, a Newell fit over the whole boundary loop), not
    from the cross product of the first three loop vertices: the latter flips to
    an inward normal at a reflex (concave) corner, which mislabels front/back
    faces and the occluding face of a contour. The outward object-space normal
    is mapped to world space with the body's normal transform (orientation
    preserving), and an arbitrary loop vertex provides the in-plane point.

    @param faceRef face whose world plane is requested
    @param bodyRef body the face belongs to (null = identity transform)
    @return the world-space plane with an outward normal, or null if undefined
    */
    /// BORROW: `faceRef`, `bodyRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static getWorldContainingPlane(
        faceRef: _PolyhedralBoundedSolidFace | null,
        bodyRef: SimpleBody | null,
    ): InfinitePlane | null {
        if (faceRef === null) {
            return null;
        }

        /// OWN: released at the end of this function
        const localPlane: InfinitePlane | null = faceRef.getContainingPlane();
        if (localPlane === null) {
            return null;
        }

        let pointOnFace: Vector3Dd | null = null;
        for (let i = 0; i < faceRef.getBoundariesList().size() && pointOnFace === null; i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const heRef: _PolyhedralBoundedSolidHalfEdge | null =
                loopRef !== null ? loopRef.getBoundaryStartHalfEdge() : null;
            if (heRef !== null && heRef.getStartingVertex() !== null) {
                pointOnFace = heRef.getStartingVertex().getPosition();
            }
        }
        if (pointOnFace === null) {
            return null;
        }

        const worldPoint: Vector3Dd = HiddenLineRenderer.transformToWorld(bodyRef, pointOnFace);
        const worldNormal: Vector3Dd =
            bodyRef === null ? localPlane.getNormal() : bodyRef.transformNormalToWorld(localPlane.getNormal());
        if (worldNormal.length() <= VSDK.EPSILON) {
            return null;
        }
        return new InfinitePlane(worldNormal.normalized(), worldPoint);
    }

    /// BORROW: `faceRef`, `bodyRef`, `cameraRef`: valid during the call
    private static isFaceVisibleFromCameraTransformed(
        faceRef: _PolyhedralBoundedSolidFace | null,
        bodyRef: SimpleBody | null,
        cameraRef: Camera | null,
    ): number {
        if (faceRef === null || cameraRef === null) {
            return 0;
        }

        const iv: Vector3Dd = new Vector3Dd(1, 0, 0);
        let viewingVector: Vector3Dd = cameraRef.getRotation().multiply(iv);
        /// OWN: released at the end of this function
        const plane: InfinitePlane | null = HiddenLineRenderer.getWorldContainingPlane(faceRef, bodyRef);
        if (plane === null) {
            return 0;
        }
        const n: Vector3Dd = plane.getNormal().normalized();

        if (cameraRef.getProjectionMode() === Camera.PROJECTION_MODE_ORTHOGONAL) {
            viewingVector = viewingVector.normalized();
            const dot: number = n.dotProduct(viewingVector);
            if (dot > VSDK.EPSILON) {
                return -1;
            } else if (dot < -VSDK.EPSILON) {
                return 1;
            }
            return 0;
        }

        const cameraPosition: Vector3Dd = cameraRef.getPosition();
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef: _PolyhedralBoundedSolidLoop | null = faceRef.getBoundariesList().get(i);
            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
            /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null = loopRef.getBoundaryStartHalfEdge()!;
            /// BORROW: `heRef`; valid in this function
            const heStartRef: _PolyhedralBoundedSolidHalfEdge = heRef;
            do {
                heRef = heRef.next();
                if (heRef === null || heRef.getStartingVertex() === null) {
                    break;
                }
                const p: Vector3Dd = HiddenLineRenderer.transformToWorld(
                    bodyRef,
                    heRef.getStartingVertex().getPosition(),
                );
                const t: Vector3Dd = p.subtract(cameraPosition).multiply(-1).normalized();
                if (t.dotProduct(n) > 0.0) {
                    return 1;
                }
            } while (heRef !== heStartRef);
        }
        return -1;
    }

    /**
    Given a set of solids, this method computes the "edge cache": a list
    of edges, where every edge gets one of three classifications:
    HIDDEN_LINE, VISIBLE_LINE or CONTOUR_LINE.
    Edges are classified according to the visibility of its participating
    faces. Note that current implementation supposes that every given
    edge is shared by exactly two planar surfaces, and that no pair of
    edges intersects. This assumption is implied here by first converting
    the solid to a polyhedral bounded representation (BREP). As VitralSDK
    BREP ensures that assumptions, current implementation is solid with
    that data structure.

    Original [APPE1967] paper makes no assumption on data representation as
    long that the representation is able to answer the question of what pair
    or surfaces share an edge, so this Vitral SDK implementation is more
    restrictive that the one of the original paper, but it is expected to me
    also more robust.
    */
    /// BORROW: `bodyRef`: kept in attribute `bodyRef`, `ownerBodyRef`, `visibleEdgeBodyRef`
    /// BORROW: `cameraRef`: valid during the call
    private static buildCache(
        solids: ArrayList<SimpleBody>,
        breps: ArrayList<PolyhedralBoundedSolid>,
        bodyRef: SimpleBody,
        cache: ArrayList<_AppelEdgeCache>,
        contourCache: ArrayList<_AppelEdgeCache>,
        cameraRef: Camera,
    ): void {
        /// BORROW: geometry of a body, or the solid converted from it; valid in this function
        let gRef: Geometry | object | null = bodyRef.getGeometry();

        if (gRef === null) {
            return;
        }

        if (!(gRef instanceof Volume)) {
            return;
        }
        if (!(gRef instanceof PolyhedralBoundedSolid)) {
            gRef = gRef.exportToPolyhedralBoundedSolid();
        }
        if (gRef === null) {
            return;
        }

        solids.add(bodyRef);
        /// BORROW: `gRef`; valid in this function
        const solidRef: PolyhedralBoundedSolid = gRef as PolyhedralBoundedSolid;
        breps.add(solidRef);

        let i: number;
        let l = 0;

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        let face1Ref: _PolyhedralBoundedSolidFace;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this function
        let face2Ref: _PolyhedralBoundedSolidFace;
        let f1: boolean;
        let f2: boolean;
        let materialLine: _AppelEdgeCache;
        let prevEnd: Vector3Dd = new Vector3Dd();

        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const eRef: _PolyhedralBoundedSolidEdge = solidRef.getEdgesList().get(i)!;

            const start: number = eRef.getStartingVertexId();
            const end: number = eRef.getEndingVertexId();
            if (start >= 0 && end >= 0) {
                const startPosition: Vector3Dd | null = eRef.getLeftHalf()!.getStartingVertex().getPosition();
                const endPosition: Vector3Dd | null = eRef.getRightHalf()!.getStartingVertex().getPosition();
                if (startPosition !== null && endPosition !== null) {
                    //--------------------------------------------------------
                    face1Ref = eRef.getLeftHalf()!.getParentLoop().getParentFace();
                    face2Ref = eRef.getRightHalf()!.getParentLoop().getParentFace();
                    f1 = HiddenLineRenderer.isFaceVisibleFromCameraTransformed(face1Ref, bodyRef, cameraRef) >= 0;
                    f2 = HiddenLineRenderer.isFaceVisibleFromCameraTransformed(face2Ref, bodyRef, cameraRef) >= 0;

                    //--------------------------------------------------------
                    materialLine = new _AppelEdgeCache();
                    materialLine.setStart(HiddenLineRenderer.transformToWorld(bodyRef, startPosition));
                    materialLine.setEnd(HiddenLineRenderer.transformToWorld(bodyRef, endPosition));
                    materialLine.setDirection(materialLine.getEnd().subtract(materialLine.getStart()));
                    materialLine.setOwnerBody(bodyRef);
                    materialLine.setLeftFace(face1Ref);
                    materialLine.setRightFace(face2Ref);
                    materialLine.setEdgeIndex(i);
                    materialLine.setOrdinal(cache.size());
                    if (l > 0 && Vector3Dd.distance(prevEnd, materialLine.getStart()) < VSDK.EPSILON) {
                        materialLine.setOnSequence(true);
                    } else {
                        materialLine.setOnSequence(false);
                    }
                    if (!f1 && !f2) {
                        // Totally hidden lines
                        materialLine.setEdgeType(_AppelEdgeCache.HIDDEN_LINE);
                    } else if ((f1 && !f2) || (!f1 && f2)) {
                        // Contour lines
                        materialLine.setEdgeType(_AppelEdgeCache.CONTOUR_LINE);
                        if (f1) {
                            materialLine.setVisibleEdgeForContourLine(face1Ref);
                        } else {
                            materialLine.setVisibleEdgeForContourLine(face2Ref);
                        }
                        materialLine.setVisibleEdgeBody(bodyRef);
                        contourCache.add(materialLine);
                    } else {
                        // Visible non contour lines
                        materialLine.setEdgeType(_AppelEdgeCache.VISIBLE_LINE);
                    }
                    cache.add(materialLine);
                    //--------------------------------------------------------
                    prevEnd = Vector3Dd.copyOf(materialLine.getEnd());
                    l++;
                }
            }
        }
    }

    /// BORROW: `cameraRef`: valid during the call
    private static computeMidpointQuantitativeInvisibility(
        solids: ArrayList<SimpleBody>,
        cameraRef: Camera,
        midpoint: Vector3Dd,
    ): number {
        // Single source of truth: delegate to the per-body kernel QI
        // (SimpleBody -> PolyhedralBoundedSolid.computeQuantitativeInvisibility),
        // which already resolves grazing lines of sight robustly. The previous
        // world-space reimplementation that lived here diverged from the kernel
        // (different LIMIT handling and normal source) and was removed so both
        // the visibility decision and the diagnostics share one computation.
        let qi = 0;
        for (let i = 0; i < solids.size(); i++) {
            qi += solids.get(i).computeQuantitativeInvisibility(cameraRef.getPosition(), midpoint);
        }
        return qi;
    }

    private static isUnitInterval(t: number): boolean {
        return t >= VSDK.EPSILON && t <= 1.0 - VSDK.EPSILON;
    }

    public static edgeTypeName(edgeType: number): string {
        switch (edgeType) {
            case _AppelEdgeCache.HIDDEN_LINE:
                return "hidden";
            case _AppelEdgeCache.CONTOUR_LINE:
                return "contour";
            case _AppelEdgeCache.VISIBLE_LINE:
                return "visible";
            default:
                return "unknown";
        }
    }

    /// OWN (return): new object; the caller owns it
    private static createEdgeDump(edge: _AppelEdgeCache): HiddenLineRenderer.AppelEdgeDump {
        /// OWN: returned to the caller
        const dump = new HiddenLineRenderer.AppelEdgeDump();
        dump.setEdgeIndex(edge.getEdgeIndex());
        dump.setEdgeType(edge.getEdgeType());
        dump.setEdgeTypeName(HiddenLineRenderer.edgeTypeName(edge.getEdgeType()));
        dump.setFace1Id(edge.getLeftFace() !== null ? edge.getLeftFace()!.getId() : -1);
        dump.setFace2Id(edge.getRightFace() !== null ? edge.getRightFace()!.getId() : -1);
        dump.setStart(new Vector3Dd(edge.getStart()));
        dump.setEnd(new Vector3Dd(edge.getEnd()));
        return dump;
    }

    /**
    Projects a segment to the normalized device coordinates of the camera
    and adds the part of it inside the view volume to a line set.
    @param projectorRef projection of the camera, computed once per rendering
    */
    /// BORROW: `lineSetRef`, `projectorRef`: valid during the call
    private static addProjectedLine(
        lineSetRef: Calligraphic2DBuffer,
        point0: Vector3Dd,
        point1: Vector3Dd,
        projectorRef: ClipSpaceLineProjector,
    ): void {
        projectorRef.addSegment(lineSetRef, point0, point1);
    }

    /**
    Adds to `segments` the line parameters where an edge (or a free line) is
    crossed in the image by a contour line: the piercing points of the
    sweeping planes "SP2" of the contours (from the eye along each contour
    line, figure [APPE1967].5) with the edge, for the contours that pierce
    the sweeping plane "SP1" of the edge (the triangle `sp1a`, `sp1b`,
    `sp1c`). The quantitative invisibility of a line of a solid can only
    change at those points.
    */
    /// BORROW: `inCameraRef`, `outputRef`: valid during the call
    private static addContourCrossings(
        inEdge: _AppelEdgeCache,
        sp1a: Vector3Dd,
        sp1b: Vector3Dd,
        sp1c: Vector3Dd,
        inCameraRef: Camera,
        contourCache: ArrayList<_AppelEdgeCache>,
        segments: _AppelEdgeSegment[],
        debugEdge: number,
        outputRef: _AppelEdgeOutput | null,
    ): void {
        // Defines plane "SP2" on figure [APPE1967].5.
        let sp2a: Vector3Dd;
        let sp2b: Vector3Dd;
        let ray: Ray = new Ray(new Vector3Dd(), new Vector3Dd());
        let t0: number;
        let i: number;
        /// BORROW: element of `contourCache`; valid in this function
        let clRef: _AppelEdgeCache; // Line "CL" on figure 5 of [APPE1967]
        let segment: _AppelEdgeSegment;
        let plane: InfinitePlane;

        const sp2c: Vector3Dd = inCameraRef.getPosition();

        for (i = 0; i < contourCache.size(); i++) {
            clRef = contourCache.get(i);
            if (clRef === inEdge) {
                // Do not break an edge with itself.
                continue;
            }
            // The contour is extended by a tolerance at both ends: a contour
            // that crosses the edge in the image at one of its vertices
            // (where it meets the next contour) must still split the edge,
            // and neither of the two contours would if they were shortened.
            // A split at an end of the edge, as from a contour that shares a
            // vertex with it, is dropped by isUnitInterval.
            ray = ray.withOrigin(clRef.getStart().subtract(clRef.getDirection().multiply(3 * VSDK.EPSILON)));
            ray = ray.withDirection(clRef.getDirection());
            t0 = ray.getDirection().length() + 6 * VSDK.EPSILON;
            ray = ray.withDirection(ray.getDirection().normalized());
            /// OWN: released at the end of this function
            const hit: Intersection | null = Triangle.doIntersectionWithTriangle(ray, sp1a, sp1b, sp1c);
            if (inEdge.getEdgeIndex() === debugEdge && hit !== null) {
                HiddenLineRenderer.debugSplit(
                    outputRef,
                    debugEdge,
                    inEdge.getEdgeIndex(),
                    "contour cl.edgeIndex=" +
                        clRef.getEdgeIndex() +
                        " sweepHit t=" +
                        hit.getT().toFixed(5) +
                        " t0=" +
                        t0.toFixed(5) +
                        " accepted=" +
                        (hit.getT() < t0),
                );
            }
            if (hit !== null && hit.getT() < t0) {
                // The breaking point in the current testing edge corresponding
                // to the passing contour is the piercing point where the
                // edge intersects with the contour's sweeping plane.
                sp2a = clRef.getStart();
                sp2b = clRef.getEnd();
                plane = new InfinitePlane(sp2a, sp2b, sp2c);
                ray = ray.withOrigin(inEdge.getStart());
                ray = ray.withDirection(inEdge.getDirection().normalized());
                /// OWN: released at the end of this function
                const planeHit: Ray | null = plane.doIntersectionFirstHit(ray);
                if (planeHit === null) {
                    HiddenLineRenderer.debugSplit(
                        outputRef,
                        debugEdge,
                        inEdge.getEdgeIndex(),
                        "  cl=" + clRef.getEdgeIndex() + " DISCARDED: edge/SP2 plane intersection null",
                    );
                    continue;
                }
                segment = new _AppelEdgeSegment();
                // Point PP2 lies on the current edge, so its parameter must
                // come from the edge/plane intersection rather than from the
                // contour line piercing the sweep triangle.
                // Point PP2 lies on the current edge, so its parameter must
                // come from the edge/plane intersection rather than from the
                // contour line piercing the sweep triangle.
                segment.setLineParameter(planeHit.getT() / inEdge.getDirection().length());
                if (!HiddenLineRenderer.isUnitInterval(segment.getLineParameter())) {
                    HiddenLineRenderer.debugSplit(
                        outputRef,
                        debugEdge,
                        inEdge.getEdgeIndex(),
                        "  cl=" +
                            clRef.getEdgeIndex() +
                            " DISCARDED: split t=" +
                            segment.getLineParameter().toFixed(5) +
                            " outside unit interval",
                    );
                    continue;
                }

                // A contour line crosses this edge in the image at parameter
                // segment.t, so the edge is split there: the quantitative
                // invisibility can only change where the edge crosses a contour.
                // Each resulting sub-segment is classified independently in
                // step 4 by its midpoint Q.I.
                HiddenLineRenderer.debugSplit(
                    outputRef,
                    debugEdge,
                    inEdge.getEdgeIndex(),
                    "  cl=" + clRef.getEdgeIndex() + " ADDED split t=" + segment.getLineParameter().toFixed(5),
                );
                segments.push(segment);
            }
        }
    }

    /**
    Sorts the breaking points of a line by their line parameter.
    */
    private static sortAndMergeSegments(segments: _AppelEdgeSegment[]): void {
        let i: number;

        Collections.sort(segments);

        // Merge coincident boundaries: when two crossings fall within tolerance
        // they delimit a zero-length (undrawable) sub-segment, but each still
        // carries a real change in quantitative invisibility. Rather than drop
        // one (which would lose its increment), SUM their deltaQI into the kept
        // boundary so step 4 accounts for every crossing.
        for (i = 0; i < segments.length - 1; i++) {
            if (segments[i]!.compareTo(segments[i + 1]!) === 0) {
                segments[i + 1]!.setDeltaQI(segments[i + 1]!.getDeltaQI() + segments[i]!.getDeltaQI());
                segments.splice(i, 1);
                i--;
            }
        }
    }

    /**
    Adds to `segments` the line parameters where a free line pierces the
    boundary of a solid: unlike the edges of the solids, which never cross
    other faces (see `buildCache`), a free line can pass through a solid (i.e.
    a reference grid through the solids standing on it), and its quantitative
    invisibility also changes there, where its visible part enters into the
    solid.
    The test is made in the coordinates of each solid, where the line
    parameter is the same (it is preserved by affine transformations): the
    crossing with the containing plane of each face is a piercing point if it
    lies on the boundary of the solid.
    */
    private static addSolidPiercings(
        solids: ArrayList<SimpleBody>,
        breps: ArrayList<PolyhedralBoundedSolid>,
        inLine: _AppelEdgeCache,
        segments: _AppelEdgeSegment[],
    ): void {
        let i: number;
        let j: number;

        for (i = 0; i < solids.size(); i++) {
            /// BORROW: element of `solids`; valid in this function
            const bodyRef: SimpleBody = solids.get(i);
            /// BORROW: element of `breps`; valid in this function
            const brepRef: PolyhedralBoundedSolid = breps.get(i);
            const a: Vector3Dd = HiddenLineRenderer.transformToLocal(bodyRef, inLine.getStart());
            const b: Vector3Dd = HiddenLineRenderer.transformToLocal(bodyRef, inLine.getEnd());

            if (!HiddenLineRenderer.segmentOverlapsMinMax(a, b, brepRef.getMinMax())) {
                continue;
            }
            for (j = 0; j < brepRef.getPolygonsList().size(); j++) {
                /// OWN: released at the end of this function
                const plane: InfinitePlane | null = brepRef.getPolygonsList().get(j)!.getContainingPlane();
                if (plane === null) {
                    continue;
                }
                const da: number = plane.pointDistance(a);
                const db: number = plane.pointDistance(b);
                if (da * db >= 0.0) {
                    // Both ends at the same side, or one of them on the plane
                    // (then it is a breaking point of the line already)
                    continue;
                }
                const t: number = da / (da - db);
                if (!HiddenLineRenderer.isUnitInterval(t)) {
                    continue;
                }
                const p: Vector3Dd = a.add(b.subtract(a).multiply(t));
                if (brepRef.doContainmentTest(p, 10 * VSDK.EPSILON) !== PolyhedralBoundedSolid.LIMIT) {
                    continue;
                }
                const segment = new _AppelEdgeSegment();
                segment.setLineParameter(t);
                segments.push(segment);
            }
        }
    }

    /// BORROW: `minmaxRef`: valid during the call
    private static segmentOverlapsMinMax(a: Vector3Dd, b: Vector3Dd, minmaxRef: Float64Array | null): boolean {
        const tolerance: number = 10 * VSDK.EPSILON;

        if (minmaxRef === null || minmaxRef.length < 6) {
            return true;
        }
        return (
            Math.max(a.x(), b.x()) >= minmaxRef[0]! - tolerance &&
            Math.min(a.x(), b.x()) <= minmaxRef[3]! + tolerance &&
            Math.max(a.y(), b.y()) >= minmaxRef[1]! - tolerance &&
            Math.min(a.y(), b.y()) <= minmaxRef[4]! + tolerance &&
            Math.max(a.z(), b.z()) >= minmaxRef[2]! - tolerance &&
            Math.min(a.z(), b.z()) <= minmaxRef[5]! + tolerance
        );
    }

    /**
    Draws a free line: a line that is not an edge of any of the solids (i.e.
    a curve or a reference grid), so it is hidden by the solids but does not
    hide anything, nor is a contour. As the lines of the solids, it is broken
    where its quantitative invisibility can change (where contour lines cross
    it in the image, and where it pierces a solid), and each sub-segment is
    classified by the quantitative invisibility of its midpoint.
    */
    /// BORROW: `inCameraRef`, `projectorRef`, `outVisibleLineSetRef`, `outHiddenLineSetRef`: valid during the call
    private static processFreeLineToBeDrawn(
        solids: ArrayList<SimpleBody>,
        breps: ArrayList<PolyhedralBoundedSolid>,
        inLine: _AppelEdgeCache,
        inCameraRef: Camera,
        projectorRef: ClipSpaceLineProjector,
        outVisibleLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        contourCache: ArrayList<_AppelEdgeCache>,
        debugEdge: number,
    ): void {
        /// OWN: handed to list `segments`
        let segment: _AppelEdgeSegment;
        let i: number;

        if (inLine.getDirection().length() < VSDK.EPSILON) {
            return;
        }

        const segments: _AppelEdgeSegment[] = [];
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(0);
        segments.push(segment);
        HiddenLineRenderer.addContourCrossings(
            inLine,
            inLine.getStart(),
            inLine.getEnd(),
            inCameraRef.getPosition(),
            inCameraRef,
            contourCache,
            segments,
            debugEdge,
            null,
        );
        HiddenLineRenderer.addSolidPiercings(solids, breps, inLine, segments);
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(1);
        segments.push(segment);
        HiddenLineRenderer.sortAndMergeSegments(segments);

        for (i = 0; i < segments.length - 1; i++) {
            const val1: number = segments[i]!.getLineParameter();
            const val2: number = segments[i + 1]!.getLineParameter();
            const pos1: Vector3Dd = inLine.getStart().add(inLine.getDirection().multiply(val1));
            const pos2: Vector3Dd = inLine.getStart().add(inLine.getDirection().multiply(val2));
            const posx: Vector3Dd = inLine.getStart().add(inLine.getDirection().multiply((val1 + val2) / 2));

            if (HiddenLineRenderer.computeMidpointQuantitativeInvisibility(solids, inCameraRef, posx) === 0) {
                HiddenLineRenderer.addProjectedLine(outVisibleLineSetRef, pos1, pos2, projectorRef);
            } else {
                HiddenLineRenderer.addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
            }
        }
    }

    /**
    This method takes an edge that is candidate to be visible, breaks it into
    segments and for each segment determines visibility. Visible segments
    are reported in `outVisibleContourLineSetRef` and
    `outVisibleNonContourLineSetRef`, and hidden segments are reported on
    `outHiddenLineSetRef`.
    PRE:
      - Current edge is known to correspond to a material line (normal or
        contour)
      - `contourCache` contains the list of contour lines
    */
    /// BORROW: `inCameraRef`, `projectorRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`,
    /// `outHiddenLineSetRef`, `edgeDumpRef`, `outputRef`: valid during the call
    private static processLineToBeDrawn(
        solids: ArrayList<SimpleBody>,
        inEdge: _AppelEdgeCache,
        inCameraRef: Camera,
        projectorRef: ClipSpaceLineProjector,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        contourCache: ArrayList<_AppelEdgeCache>,
        edgeDumpRef: HiddenLineRenderer.AppelEdgeDump | null,
        debugEdge: number,
        outputRef: _AppelEdgeOutput | null,
    ): void {
        //- 1. Compute the sweep plane triangle ---------------------------
        // Defines plane "SP1" on figure [APPE1967].5.
        const sp1a: Vector3Dd = inEdge.getStart();
        const sp1b: Vector3Dd = inEdge.getEnd();
        const sp1c: Vector3Dd = inCameraRef.getPosition();

        //- 2. Break current edge into segments ---------------------------
        /// OWN: handed to list `segments`
        let segment: _AppelEdgeSegment;
        let i: number;

        const segments: _AppelEdgeSegment[] = [];
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(0);
        segment.setDeltaQI(0);
        segments.push(segment);
        HiddenLineRenderer.addContourCrossings(
            inEdge,
            sp1a,
            sp1b,
            sp1c,
            inCameraRef,
            contourCache,
            segments,
            debugEdge,
            outputRef,
        );
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(1);
        segments.push(segment);

        //- 3. Sort segment set -------------------------------------------
        HiddenLineRenderer.sortAndMergeSegments(segments);

        //- 4. Determine visibility of each sub-segment by its midpoint Q.I. -
        // The contour crossings (step 2) partition the edge into sub-segments of
        // UNIFORM visibility (the quantitative invisibility can change only where
        // the edge crosses a contour). Each sub-segment is classified by the
        // robust kernel Q.I. sampled at its midpoint
        // (PolyhedralBoundedSolid.computeQuantitativeInvisibility, delegated to
        // PolyhedralBoundedSolidPredicates). Incremental +/-1 deltaQI propagation
        // (Appel's original scheme) was investigated and dropped: the cheap
        // per-crossing deltaQI sign could not be made to reproduce the robust Q.I.
        // even at non-grazing orientations, so per-sub-segment sampling is the
        // correct classifier. See doc plan-stage09-appel-hidden-line-plan.md (P4).
        let pos1: Vector3Dd;
        let pos2: Vector3Dd;

        for (i = 0; i < segments.length - 1; i++) {
            const val1: number = segments[i]!.getLineParameter();
            const val2: number = segments[i + 1]!.getLineParameter();
            pos1 = inEdge.getStart().add(inEdge.getDirection().multiply(val1));
            pos2 = inEdge.getStart().add(inEdge.getDirection().multiply(val2));
            const posx: Vector3Dd = inEdge.getStart().add(inEdge.getDirection().multiply((val1 + val2) / 2));

            const midpointQi: number = HiddenLineRenderer.computeMidpointQuantitativeInvisibility(
                solids,
                inCameraRef,
                posx,
            );

            if (midpointQi === 0) {
                if (inEdge.getEdgeType() === _AppelEdgeCache.CONTOUR_LINE) {
                    HiddenLineRenderer.addProjectedLine(outVisibleContourLineSetRef, pos1, pos2, projectorRef);
                } else {
                    HiddenLineRenderer.addProjectedLine(outVisibleNonContourLineSetRef, pos1, pos2, projectorRef);
                }
            } else {
                HiddenLineRenderer.addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
            }

            if (edgeDumpRef !== null) {
                const segmentDump = new HiddenLineRenderer.AppelSegmentDump();
                segmentDump.setTStart(val1);
                segmentDump.setTEnd(val2);
                segmentDump.setStart(new Vector3Dd(pos1));
                segmentDump.setEnd(new Vector3Dd(pos2));
                segmentDump.setMidpoint(new Vector3Dd(posx));
                segmentDump.setMidpointQuantitativeInvisibility(midpointQi);
                segmentDump.setClassification(midpointQi === 0 ? "visible" : "hidden");
                edgeDumpRef.getSegments().add(segmentDump);
            }
        }

        //segments = null;
    }

    /**
    Given a viewing camera and a set of bodies, this method generates three
    sets of lines for visible/hidden line rendering, as described in
    paper [APPE1967] and section [FOLE1992].15.3.2. The resulting line sets
    are projected to 2D calligraphic buffers and separated into visible
    contour, visible non-contour and hidden segments.
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public static executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
    ): void;
    /**
    As `executeAppelAlgorithm`, also presenting sets of free lines: lines
    that are not edges of the solids (i.e. curves, or a reference grid), given
    in world coordinates, which are hidden by the solids but do not hide
    anything. The visible and hidden parts of the lines of
    `inFreeLineSets.get(i)` are reported in `outVisibleFreeLineSets.get(i)` and
    `outHiddenFreeLineSets.get(i)`, so each set can be drawn with its own
    style.
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public static executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        inFreeLineSets: List<Calligraphic3DBuffer>,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer>,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer>,
    ): void;
    public static executeAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        inFreeLineSets?: List<Calligraphic3DBuffer>,
        outVisibleFreeLineSets?: List<Calligraphic2DBuffer>,
        outHiddenFreeLineSets?: List<Calligraphic2DBuffer>,
    ): void {
        if (inFreeLineSets !== undefined) {
            HiddenLineRenderer.runAppelAlgorithm(
                inSimpleBodyArray,
                inCameraRef,
                outVisibleContourLineSetRef,
                outVisibleNonContourLineSetRef,
                outHiddenLineSetRef,
                false,
                inFreeLineSets,
                outVisibleFreeLineSets!,
                outHiddenFreeLineSets!,
            );
            return;
        }
        // Rendering path: do not collect the per-edge diagnostic dump, which
        // also lets each edge skip the diagnostic-only seed Q.I. sample and the
        // image-space deltaQI projection.
        HiddenLineRenderer.runAppelAlgorithm(
            inSimpleBodyArray,
            inCameraRef,
            outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef,
            outHiddenLineSetRef,
            false,
            null,
            null,
            null,
        );
    }

    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    public static executeAppelAlgorithmWithDiagnostics(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
    ): HiddenLineRenderer.AppelAlgorithmDump {
        return HiddenLineRenderer.runAppelAlgorithm(
            inSimpleBodyArray,
            inCameraRef,
            outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef,
            outHiddenLineSetRef,
            true,
            null,
            null,
            null,
        );
    }

    /**
    Processes the free lines (see `executeAppelAlgorithm`) of a prepared
    rendering.
    Package method in Java.
    */
    public static processFreeLineSets(
        generation: _AppelRenderGeneration,
        inFreeLineSets: List<Calligraphic3DBuffer>,
        outVisibleFreeLineSets: List<Calligraphic2DBuffer>,
        outHiddenFreeLineSets: List<Calligraphic2DBuffer>,
    ): void {
        let i: number;
        let j: number;

        for (i = 0; i < inFreeLineSets.size(); i++) {
            /// BORROW: element of `inFreeLineSets`; valid in this function
            const linesRef: Calligraphic3DBuffer = inFreeLineSets.get(i);
            for (j = 0; j < linesRef.getNumLines(); j++) {
                const ends: Vector3Dd[] = linesRef.get3DLine(j);
                const freeLine = new _AppelEdgeCache();
                freeLine.setStart(ends[0]!);
                freeLine.setEnd(ends[1]!);
                freeLine.setDirection(freeLine.getEnd().subtract(freeLine.getStart()));
                freeLine.setEdgeType(_AppelEdgeCache.VISIBLE_LINE);
                // Not an edge of a solid (nor selectable by debugEdgeIndex)
                freeLine.setEdgeIndex(HiddenLineRenderer.FREE_LINE_EDGE_INDEX);
                HiddenLineRenderer.processFreeLineToBeDrawn(
                    generation.getSolids(),
                    generation.getBreps(),
                    freeLine,
                    generation.getCamera(),
                    generation.getProjector(),
                    outVisibleFreeLineSets.get(i),
                    outHiddenFreeLineSets.get(i),
                    generation.getContourCache(),
                    generation.getDebugEdgeIndex(),
                );
            }
        }
    }

    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef`
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef`
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef`
    /// BORROW: `inFreeLineSetsRef`, `outVisibleFreeLineSetsRef`, `outHiddenFreeLineSetsRef`: valid during the call
    private static runAppelAlgorithm(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        outVisibleContourLineSetRef: Calligraphic2DBuffer,
        outVisibleNonContourLineSetRef: Calligraphic2DBuffer,
        outHiddenLineSetRef: Calligraphic2DBuffer,
        collectDiagnostics: boolean,
        inFreeLineSetsRef: List<Calligraphic3DBuffer> | null,
        outVisibleFreeLineSetsRef: List<Calligraphic2DBuffer> | null,
        outHiddenFreeLineSetsRef: List<Calligraphic2DBuffer> | null,
    ): HiddenLineRenderer.AppelAlgorithmDump {
        //-----------------------------------------------------------------
        const generation: _AppelRenderGeneration = HiddenLineRenderer.prepareGeneration(
            inSimpleBodyArray,
            inCameraRef,
            collectDiagnostics,
        );
        const dump = new HiddenLineRenderer.AppelAlgorithmDump();
        const output = new _AppelEdgeOutput(
            outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef,
            outHiddenLineSetRef,
        );
        output.setEdgeDumps(collectDiagnostics ? dump.getEdges() : null);

        //-----------------------------------------------------------------
        const querySolids: ArrayList<PolyhedralBoundedSolid> = HiddenLineRenderer.beginVisibilityQueries(
            generation,
            generation,
        );
        try {
            HiddenLineRenderer.processEdgeRange(generation, 0, generation.getCache().size(), output);
            if (inFreeLineSetsRef !== null) {
                HiddenLineRenderer.processFreeLineSets(
                    generation,
                    inFreeLineSetsRef,
                    outVisibleFreeLineSetsRef!,
                    outHiddenFreeLineSetsRef!,
                );
            }
        } finally {
            HiddenLineRenderer.endVisibilityQueries(querySolids, generation);
        }
        //-----------------------------------------------------------------
        return dump;
    }

    /**
    Prepares a rendering: builds the edge cache and the contour cache of the
    given bodies as seen by the given camera (see `buildCache`), and the
    projection of the camera.
    Package method in Java.
    @param inSimpleBodyArray bodies to draw; those whose geometry is not a
    volume exported to a boundary representation are left out
    @param inCameraRef camera of the view; the generation keeps it (callers
    that need it frozen give a copy)
    @param collectDiagnostics true to collect the dump of each edge
    @return the prepared generation
    */
    /// BORROW: `inCameraRef`: kept in attribute `inCameraRef`
    public static prepareGeneration(
        inSimpleBodyArray: ArrayList<SimpleBody> | readonly SimpleBody[],
        inCameraRef: Camera,
        collectDiagnostics: boolean,
    ): _AppelRenderGeneration {
        const generation = new _AppelRenderGeneration();
        let i: number;

        generation.setCamera(inCameraRef);
        generation.setCollectDiagnostics(collectDiagnostics);
        generation.setDebugEdgeIndex(HiddenLineRenderer.debugEdgeIndex);
        generation.setOnlyPolyhedralBoundedSolids(true);
        const bodies: ArrayList<SimpleBody> =
            inSimpleBodyArray instanceof ArrayList ? inSimpleBodyArray : new ArrayList<SimpleBody>(inSimpleBodyArray);
        for (i = 0; i < bodies.size(); i++) {
            HiddenLineRenderer.buildCache(
                generation.getSolids(),
                generation.getBreps(),
                bodies.get(i),
                generation.getCache(),
                generation.getContourCache(),
                inCameraRef,
            );
        }
        for (i = 0; i < generation.getSolids().size(); i++) {
            if (!(generation.getSolids().get(i).getGeometry() instanceof PolyhedralBoundedSolid)) {
                generation.setOnlyPolyhedralBoundedSolids(false);
            }
        }
        generation.setProjector(new ClipSpaceLineProjector(inCameraRef));
        return generation;
    }

    /**
    Snapshots each solid's face planes and tolerance once: every edge issues
    many quantitative-invisibility samples against these unchanged solids,
    so caching avoids recomputing each face plane per ray per sample (the
    dominant cost on dense models such as the kurlanderBowl). A solid shared
    by several bodies is prepared once.
    Package method in Java.
    @param generation prepared rendering
    @param ownerRef the rendering that takes the caches
    @return the solids whose caches were begun, for `endVisibilityQueries`
    */
    /// BORROW: `ownerRef`: kept in attribute `ownerRef`
    public static beginVisibilityQueries(
        generation: _AppelRenderGeneration,
        ownerRef: object,
    ): ArrayList<PolyhedralBoundedSolid> {
        const querySolids: ArrayList<PolyhedralBoundedSolid> = new ArrayList<PolyhedralBoundedSolid>();
        const seen: Set<PolyhedralBoundedSolid> = new Set<PolyhedralBoundedSolid>();
        let i: number;

        for (i = 0; i < generation.getSolids().size(); i++) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const geometryRef: Geometry | null = generation.getSolids().get(i).getGeometry();
            if (geometryRef instanceof PolyhedralBoundedSolid && !seen.has(geometryRef)) {
                seen.add(geometryRef);
                querySolids.add(geometryRef);
            }
        }
        _AppelQueryCacheOwners.acquire(querySolids, ownerRef);
        try {
            for (i = 0; i < querySolids.size(); i++) {
                querySolids.get(i).beginVisibilityQueries();
            }
        } catch (e) {
            HiddenLineRenderer.endVisibilityQueries(querySolids, ownerRef);
            throw e;
        }
        return querySolids;
    }

    /**
    Releases the caches taken by `beginVisibilityQueries`; nobody may be
    querying the solids any more.
    Package method in Java.
    */
    /// BORROW: `ownerRef`: valid during the call
    public static endVisibilityQueries(querySolids: ArrayList<PolyhedralBoundedSolid>, ownerRef: object): void {
        try {
            for (let i = 0; i < querySolids.size(); i++) {
                querySolids.get(i).endVisibilityQueries();
            }
        } finally {
            _AppelQueryCacheOwners.release(querySolids, ownerRef);
        }
    }

    /**
    @param solidRef a boundary representation
    @return true while a rendering (serial or parallel) is querying the
    solid, whose visibility-query caches are then in use: the solid must not
    be edited until it ends
    */
    /// BORROW: `solidRef`: valid during the call
    public static isQueryingSolid(solidRef: PolyhedralBoundedSolid): boolean {
        return _AppelQueryCacheOwners.isTaken(solidRef);
    }

    /**
    Processes the edges of a prepared rendering whose ordinals are in
    [`firstEdge`, `endEdge`), in order, reporting their segments (and
    diagnostics) in `output`. It only reads the generation and the solids,
    so disjoint ranges can be processed independently, each one with its own
    output.
    Package method in Java.
    */
    public static processEdgeRange(
        generation: _AppelRenderGeneration,
        firstEdge: number,
        endEdge: number,
        output: _AppelEdgeOutput,
    ): void {
        let edge: _AppelEdgeCache;
        let i: number;

        for (i = firstEdge; i < endEdge; i++) {
            edge = generation.getCache().get(i);
            /// OWN: handed to list `output.getEdgeDumps()`
            const edgeDump: HiddenLineRenderer.AppelEdgeDump | null = generation.isCollectDiagnostics()
                ? HiddenLineRenderer.createEdgeDump(edge)
                : null;
            // Every cached edge is resolved through the quantitative
            // invisibility test, including those whose two adjacent faces are
            // both back-facing (edgeType HIDDEN_LINE). Such an edge must NOT be
            // assumed hidden: the "both faces back-facing => invisible"
            // shortcut is only sound for convex bodies. On a concave solid
            // (e.g. the kurlanderBowl) a both-back-facing edge can be genuinely
            // visible, so its visibility is determined by QI like any other
            // line, consistent with [APPE1967] which makes no convexity
            // assumption.
            switch (edge.getEdgeType()) {
                case _AppelEdgeCache.HIDDEN_LINE:
                case _AppelEdgeCache.CONTOUR_LINE:
                case _AppelEdgeCache.VISIBLE_LINE:
                    HiddenLineRenderer.processLineToBeDrawn(
                        generation.getSolids(),
                        edge,
                        generation.getCamera(),
                        generation.getProjector(),
                        output.getVisibleContourLines(),
                        output.getVisibleNonContourLines(),
                        output.getHiddenLines(),
                        generation.getContourCache(),
                        edgeDump,
                        generation.getDebugEdgeIndex(),
                        output,
                    );
                    break;
                default:
                    break;
            }
            if (edgeDump !== null && output.getEdgeDumps() !== null) {
                output.getEdgeDumps()!.add(edgeDump);
            }
        }
    }
}

export namespace HiddenLineRenderer {
    export class AppelAlgorithmDump extends RenderingElement {
        private readonly edges: ArrayList<AppelEdgeDump> = new ArrayList<AppelEdgeDump>();

        public getEdges(): ArrayList<AppelEdgeDump> {
            return this.edges;
        }
    }

    export class AppelEdgeDump extends RenderingElement {
        private edgeIndex = 0;
        private edgeType = 0;
        private edgeTypeName: string | null = null;
        private face1Id = 0;
        private face2Id = 0;
        private start: Vector3Dd | null = null;
        private end: Vector3Dd | null = null;
        private initialQuantitativeInvisibility = 0;
        private readonly segments: ArrayList<AppelSegmentDump> = new ArrayList<AppelSegmentDump>();
        private readonly events: ArrayList<AppelEventDump> = new ArrayList<AppelEventDump>();

        public getEdgeIndex(): number {
            return this.edgeIndex;
        }

        public setEdgeIndex(value: number): void {
            this.edgeIndex = value;
        }

        public getEdgeType(): number {
            return this.edgeType;
        }

        public setEdgeType(value: number): void {
            this.edgeType = value;
        }

        public getEdgeTypeName(): string | null {
            return this.edgeTypeName;
        }

        public setEdgeTypeName(value: string | null): void {
            this.edgeTypeName = value;
        }

        public getFace1Id(): number {
            return this.face1Id;
        }

        public setFace1Id(value: number): void {
            this.face1Id = value;
        }

        public getFace2Id(): number {
            return this.face2Id;
        }

        public setFace2Id(value: number): void {
            this.face2Id = value;
        }

        public getStart(): Vector3Dd | null {
            return this.start;
        }

        public setStart(value: Vector3Dd | null): void {
            this.start = value;
        }

        public getEnd(): Vector3Dd | null {
            return this.end;
        }

        public setEnd(value: Vector3Dd | null): void {
            this.end = value;
        }

        public getInitialQuantitativeInvisibility(): number {
            return this.initialQuantitativeInvisibility;
        }

        public getSegments(): ArrayList<AppelSegmentDump> {
            return this.segments;
        }

        public getEvents(): ArrayList<AppelEventDump> {
            return this.events;
        }
    }

    export class AppelSegmentDump extends RenderingElement {
        private tStart = 0.0;
        private tEnd = 0.0;
        private start: Vector3Dd | null = null;
        private end: Vector3Dd | null = null;
        private midpoint: Vector3Dd | null = null;
        private midpointQuantitativeInvisibility = 0;
        private readonly midpointContributorFaceIds: ArrayList<number> = new ArrayList<number>();
        private classification: string | null = null;

        public getTStart(): number {
            return this.tStart;
        }

        public setTStart(value: number): void {
            this.tStart = value;
        }

        public getTEnd(): number {
            return this.tEnd;
        }

        public setTEnd(value: number): void {
            this.tEnd = value;
        }

        public getStart(): Vector3Dd | null {
            return this.start;
        }

        public setStart(value: Vector3Dd | null): void {
            this.start = value;
        }

        public getEnd(): Vector3Dd | null {
            return this.end;
        }

        public setEnd(value: Vector3Dd | null): void {
            this.end = value;
        }

        public getMidpoint(): Vector3Dd | null {
            return this.midpoint;
        }

        public setMidpoint(value: Vector3Dd | null): void {
            this.midpoint = value;
        }

        public getMidpointQuantitativeInvisibility(): number {
            return this.midpointQuantitativeInvisibility;
        }

        public setMidpointQuantitativeInvisibility(value: number): void {
            this.midpointQuantitativeInvisibility = value;
        }

        public getMidpointContributorFaceIds(): ArrayList<number> {
            return this.midpointContributorFaceIds;
        }

        public getClassification(): string | null {
            return this.classification;
        }

        public setClassification(value: string | null): void {
            this.classification = value;
        }
    }

    export class AppelEventDump extends RenderingElement {
        private lineParameter = 0.0;
        private deltaQI = 0;
        private contourEdgeIndex = 0;
        private visibleFaceId = 0;

        public getLineParameter(): number {
            return this.lineParameter;
        }

        public getDeltaQI(): number {
            return this.deltaQI;
        }

        public getContourEdgeIndex(): number {
            return this.contourEdgeIndex;
        }

        public getVisibleFaceId(): number {
            return this.visibleFaceId;
        }
    }
}
