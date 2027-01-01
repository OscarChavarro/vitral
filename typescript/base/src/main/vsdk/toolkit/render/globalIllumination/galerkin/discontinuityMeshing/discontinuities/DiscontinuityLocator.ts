import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { WeilerAthertonPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
import { Polygon2D } from "../../../../../environment/geometry/surface/polygon/Polygon2D.js";
import { CentralProjection } from "../geometry/CentralProjection.js";
import { PlanarPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.js";
import type { SourcePolygon } from "../geometry/SourcePolygon.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import { DiscontinuitySegment } from "./DiscontinuitySegment.js";
import { DiscontinuityTable } from "./DiscontinuityTable.js";
import type { OccluderIndex } from "./OccluderIndex.js";
import { ShadowRegions } from "./ShadowRegions.js";
import { ReentrantPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";

/**
The discontinuity location of one receiver patch, before the solve:

- D0: the contact lines of the patches that touch or cross the receiver;
- for every source polygon of level <= N facing the receiver: the shadow
  S_v of the occluders seen from every source vertex v (central projection
  onto the receiver plane, union with Weiler-Atherton), whose edges are the
  VE events; the umbra (intersection of the S_v) and the penumbra (their
  union minus the umbra); and the EV events, the projection of the source
  through every occluder vertex. VE and EV segments are clipped to the
  closed penumbra.

The segments are clipped to the patch, the ones on its boundary dropped,
collinear overlapping ones merged and the rest sorted in canonical order.
The occluders of a source are the patches with a part in front of both the
receiver and the source, facing the source (the shadow rays only hit front
faces), taken from the OccluderIndex candidates and inside the shaft, the
convex hull of the source and the receiver (a patch outside it cuts no
segment between them). An abandoned clip leaves
the pair unclassified and without segments, and so does a pair over one of
the budgets: more than MAXIMUM_OCCLUDERS_PER_PAIR occluders, or more than
MAXIMUM_EVENT_SEGMENTS_PER_PAIR VE and EV segments. They bound the work and
the memory of one pair, so that the location of a large scene grows with its
pairs, not with their product by the scene size; its unclassified pairs fall
back to shadow rays.
Writes only the receiver's DiscontinuityTable; the clipper is the worker's.
Stateless.
TypeScript: the abandoned flag of the C++ (bool *) is a one element array.
*/
export class DiscontinuityLocator {
    private static readonly RELATIVE_TOLERANCE = 1.0e-7;
    // The Weiler-Atherton clipper merges vertices closer than 1e-4 (absolute)
    // and fails on polygons of that size: shadow pieces thinner than ten
    // times that are dropped (their shadow is negligible)
    private static readonly MINIMUM_PIECE_WIDTH = 1.0e-3;
    private static readonly CLIPPER_MERGE_DISTANCE = 2.0e-4;
    // Budgets of one (receiver, source) pair
    private static readonly MAXIMUM_OCCLUDERS_PER_PAIR = 128;
    private static readonly MAXIMUM_EVENT_SEGMENTS_PER_PAIR = 2048;

    private constructor() {}

    private static planeDistance(normal: Vector3Dd, constant: number, point: Vector3Dd): number {
        return normal.dotProduct(point) + constant;
    }

    /// BORROW: `meshRef`, `polygonRef`: valid during the call
    private static patchPolygon(meshRef: PatchMesh, polygonRef: Vector3Dd[]): void {
        polygonRef.length = 0;
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = meshRef.getFace();
        for (let i = 0; i < patchRef.getNumberOfVertices(); i++) {
            polygonRef.push(patchRef.getPosition(i));
        }
    }

    /** The box of the patch: minimum and maximum, as C++'s java::Math::min and max (a < b ? a : b) */
    /// BORROW: `meshRef`: valid during the call
    private static patchBox(meshRef: PatchMesh, minimumMaximum: Vector3Dd[]): void {
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = meshRef.getFace();
        let minimum = patchRef.getPosition(0);
        let maximum = minimum;
        for (let i = 1; i < patchRef.getNumberOfVertices(); i++) {
            const p = patchRef.getPosition(i);
            minimum = new Vector3Dd(
                DiscontinuityLocator.min(minimum.x(), p.x()),
                DiscontinuityLocator.min(minimum.y(), p.y()),
                DiscontinuityLocator.min(minimum.z(), p.z()),
            );
            maximum = new Vector3Dd(
                DiscontinuityLocator.max(maximum.x(), p.x()),
                DiscontinuityLocator.max(maximum.y(), p.y()),
                DiscontinuityLocator.max(maximum.z(), p.z()),
            );
        }
        minimumMaximum[0] = minimum;
        minimumMaximum[1] = maximum;
    }

    /** C++ java::Math::min(double, double) */
    private static min(a: number, b: number): number {
        return a < b ? a : b;
    }

    /** C++ java::Math::max(double, double) */
    private static max(a: number, b: number): number {
        return a > b ? a : b;
    }

    /**
    Width estimate 2 area / perimeter, against MINIMUM_PIECE_WIDTH
    */
    private static isTooThin(polygon: readonly Vector2Dd[]): boolean {
        let perimeter = 0.0;
        const n = polygon.length;
        for (let i = 0; i < n; i++) {
            perimeter += polygon[(i + 1) % n]!.subtract(polygon[i]!).length();
        }
        return PlanarPolygonClipper.doubleSignedArea(polygon) < DiscontinuityLocator.MINIMUM_PIECE_WIDTH * perimeter;
    }

    /**
    Clips the segment to the patch and adds it, unless nothing is left or it
    lies on the patch boundary
    */
    /// BORROW: `receiverRef`, `segmentsRef`: valid during the call
    private static addSegment(
        receiverRef: PatchMesh,
        a: Vector2Dd,
        b: Vector2Dd,
        model: DiscontinuitySegment,
        tolerance: number,
        segmentsRef: DiscontinuitySegment[],
    ): void {
        const start = new Vector2Dd(a);
        const end = new Vector2Dd(b);
        if (!PlanarPolygonClipper.clipSegmentToConvex(receiverRef.getOutline(), start, end, 0.0)) {
            return;
        }
        if (
            end.subtract(start).length() <= tolerance ||
            PlanarPolygonClipper.liesOnConvexBoundary(receiverRef.getOutline(), start, end, tolerance)
        ) {
            return;
        }
        segmentsRef.push(model.withEnds(start, end));
    }

    /**
    D0: the lines where another patch touches or crosses the receiver plane, on
    the front side of the receiver ([BAUM1991])
    */
    /// BORROW: `receiverRef`, `meshesRef`, `indexRef`, `candidatesRef`, `bufferRef`, `segmentsRef`: valid during the
    /// call
    private static addContactSegments(
        receiverRef: PatchMesh,
        meshesRef: readonly PatchMesh[],
        indexRef: OccluderIndex,
        tolerance: number,
        candidatesRef: number[],
        bufferRef: number[],
        segmentsRef: DiscontinuitySegment[],
    ): void {
        const frame = receiverRef.getFrame();
        const normal = frame.getNormal();
        const constant = -normal.dotProduct(frame.getOrigin());
        const polygon: Vector3Dd[] = [];
        // A contact line lies on the receiver: only the patches whose box meets its box can give one
        const box: Vector3Dd[] = [];
        DiscontinuityLocator.patchBox(receiverRef, box);
        indexRef.query(box[0]!, box[1]!, tolerance, candidatesRef, bufferRef);
        const distance = new Float64Array(4);
        for (let c = 0; c < candidatesRef.length; c++) {
            /// BORROW: element of `meshesRef`; valid in this function
            const otherRef = meshesRef[candidatesRef[c]!]!;
            if (otherRef === receiverRef || otherRef.getFaceIndex() === receiverRef.getTwinFaceIndex()) {
                continue;
            }
            DiscontinuityLocator.patchPolygon(otherRef, polygon);
            const n = polygon.length;
            let front = false;
            let allOn = true;
            for (let i = 0; i < n; i++) {
                distance[i] = DiscontinuityLocator.planeDistance(normal, constant, polygon[i]!);
                front = front || distance[i]! > tolerance;
                allOn = allOn && Math.abs(distance[i]!) <= tolerance;
            }
            const model = new DiscontinuitySegment(
                new Vector2Dd(),
                new Vector2Dd(),
                DiscontinuitySegment.Type.D0,
                0,
                -1,
                otherRef.getIndex(),
            );
            // A coplanar patch continues the surface: no contact line
            if (allOn || !front) {
                continue;
            }
            // The points of the polygon on the plane: its vertices on it and its edge crossings
            const points: Vector3Dd[] = [];
            for (let i = 0; i < n; i++) {
                const j = (i + 1) % n;
                if (Math.abs(distance[i]!) <= tolerance) {
                    points.push(polygon[i]!);
                } else if (Math.abs(distance[j]!) > tolerance && distance[i]! > 0.0 !== distance[j]! > 0.0) {
                    const u = distance[i]! / (distance[i]! - distance[j]!);
                    points.push(polygon[i]!.add(polygon[j]!.subtract(polygon[i]!).multiply(u)));
                }
            }
            if (points.length < 2) {
                continue;
            }
            // The farthest pair (the polygon is convex: its section is a segment)
            let bestI = 0;
            let bestJ = 1;
            let best = -1.0;
            for (let i = 0; i < points.length; i++) {
                for (let j = i + 1; j < points.length; j++) {
                    const d = points[i]!.distance(points[j]!);
                    if (d > best) {
                        best = d;
                        bestI = i;
                        bestJ = j;
                    }
                }
            }
            DiscontinuityLocator.addSegment(
                receiverRef,
                frame.toPlane(points[bestI]!),
                frame.toPlane(points[bestJ]!),
                model,
                tolerance,
                segmentsRef,
            );
        }
    }

    /// BORROW: `receiverRef`, `sourceRef`, `candidateRef`: valid during the call
    private static isOccluder(
        receiverRef: PatchMesh,
        sourceRef: SourcePolygon,
        candidateRef: PatchMesh,
        boxMinimum: Vector3Dd,
        boxMaximum: Vector3Dd,
        tolerance: number,
    ): boolean {
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = candidateRef.getFace();
        if (
            candidateRef === receiverRef ||
            candidateRef.getFaceIndex() === receiverRef.getTwinFaceIndex() ||
            candidateRef.getSourcePolygonIndex() === sourceRef.getIndex()
        ) {
            return false;
        }
        const normal = receiverRef.getFrame().getNormal();
        const constant = -normal.dotProduct(receiverRef.getFrame().getOrigin());
        let frontOfReceiver = false;
        let frontOfSource = false;
        let offSourcePlane = false;
        const lo = [0.0, 0.0, 0.0];
        const hi = [0.0, 0.0, 0.0];
        for (let i = 0; i < patchRef.getNumberOfVertices(); i++) {
            const p = patchRef.getPosition(i);
            frontOfReceiver = frontOfReceiver || DiscontinuityLocator.planeDistance(normal, constant, p) > tolerance;
            const sourceDistance = DiscontinuityLocator.planeDistance(
                sourceRef.getNormal(),
                sourceRef.getConstant(),
                p,
            );
            frontOfSource = frontOfSource || sourceDistance > tolerance;
            offSourcePlane = offSourcePlane || Math.abs(sourceDistance) > tolerance;
            for (let k = 0; k < 3; k++) {
                const c = p.component(k);
                lo[k] = i === 0 || c < lo[k]! ? c : lo[k]!;
                hi[k] = i === 0 || c > hi[k]! ? c : hi[k]!;
            }
        }
        if (!frontOfReceiver || !frontOfSource || !offSourcePlane) {
            return false;
        }
        for (let k = 0; k < 3; k++) {
            if (hi[k]! < boxMinimum.component(k) - tolerance || lo[k]! > boxMaximum.component(k) + tolerance) {
                return false;
            }
        }
        // Facing some source vertex
        for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
            if (patchRef.getNormal().dotProduct(sourceRef.getVertex(i)) + patchRef.getPlaneConstant() > tolerance) {
                return true;
            }
        }
        return false;
    }

    /**
    The supporting planes of the convex hull of the source and the receiver
    (the shaft of [HAIN1991], exact for two convex polygons): the planes
    through an edge of one polygon and a vertex of the other that leave every
    vertex of both on their negative side (within the tolerance). A non convex
    source polygon only misses some hull planes: the shaft stays conservative.
    The planes of the two polygons themselves are tested by isOccluder
    */
    /// BORROW: `receiverRef`, `sourceRef`, `normalsRef`, `constantsRef`: valid during the call
    private static shaftPlanes(
        receiverRef: PatchMesh,
        sourceRef: SourcePolygon,
        tolerance: number,
        normalsRef: Vector3Dd[],
        constantsRef: number[],
    ): void {
        normalsRef.length = 0;
        constantsRef.length = 0;
        const sourcePoints: Vector3Dd[] = [];
        const receiverPoints: Vector3Dd[] = [];
        const sourceNext: number[] = [];
        const receiverNext: number[] = [];
        for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
            sourcePoints.push(sourceRef.getVertex(i));
            sourceNext.push(sourceRef.nextInLoop(i));
        }
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = receiverRef.getFace();
        for (let i = 0; i < patchRef.getNumberOfVertices(); i++) {
            receiverPoints.push(patchRef.getPosition(i));
            receiverNext.push((i + 1) % patchRef.getNumberOfVertices());
        }
        for (let side = 0; side < 2; side++) {
            const edges = side === 0 ? sourcePoints : receiverPoints;
            const next = side === 0 ? sourceNext : receiverNext;
            const apexes = side === 0 ? receiverPoints : sourcePoints;
            for (let e = 0; e < edges.length; e++) {
                const a = edges[e]!;
                const edge = edges[next[e]!]!.subtract(a);
                for (let v = 0; v < apexes.length; v++) {
                    let normal = edge.crossProduct(apexes[v]!.subtract(a));
                    const length = normal.length();
                    if (length <= tolerance * edge.length()) {
                        continue;
                    }
                    normal = normal.multiply(1.0 / length);
                    const constant = -normal.dotProduct(a);
                    let below = true;
                    let above = true;
                    for (let k = 0; k < 2 && (below || above); k++) {
                        const points = k === 0 ? sourcePoints : receiverPoints;
                        for (let i = 0; i < points.length; i++) {
                            const distance = DiscontinuityLocator.planeDistance(normal, constant, points[i]!);
                            below = below && distance <= tolerance;
                            above = above && distance >= -tolerance;
                        }
                    }
                    if (below) {
                        normalsRef.push(normal);
                        constantsRef.push(constant);
                    } else if (above) {
                        normalsRef.push(normal.multiply(-1.0));
                        constantsRef.push(-constant);
                    }
                }
            }
        }
    }

    /**
    False when every vertex of the candidate lies beyond one shaft plane: it
    cuts no segment from the source to the receiver
    */
    /// BORROW: `candidateRef`: valid during the call
    private static insideShaft(
        candidateRef: PatchMesh,
        normals: readonly Vector3Dd[],
        constants: readonly number[],
        tolerance: number,
    ): boolean {
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = candidateRef.getFace();
        for (let p = 0; p < normals.length; p++) {
            let beyond = true;
            for (let i = 0; i < patchRef.getNumberOfVertices() && beyond; i++) {
                beyond =
                    DiscontinuityLocator.planeDistance(normals[p]!, constants[p]!, patchRef.getPosition(i)) > tolerance;
            }
            if (beyond) {
                return false;
            }
        }
        return true;
    }

    /**
    The polygon cleaned for the clipper (see PlanarPolygonClipper.sanitizePolygon);
    null when nothing is left
    */
    /// OWN: `polygon`: ownership passes to the callee
    /// OWN (return): new object; the caller owns it
    private static sanitized(polygon: Polygon2D | null): Polygon2D | null {
        if (polygon === null) {
            return null;
        }
        /// OWN: returned to the caller
        const clean = new Polygon2D();
        PlanarPolygonClipper.sanitizePolygon(
            polygon,
            DiscontinuityLocator.CLIPPER_MERGE_DISTANCE,
            DiscontinuityLocator.MINIMUM_PIECE_WIDTH,
            clean,
        );
        if (!PlanarPolygonClipper.hasArea(clean)) {
            return null;
        }
        return clean;
    }

    /**
    Union of two polygons. Either may be null
    */
    /// OWN: `accumulated`, `added`: taken by the callee: released there, or returned as the result
    /// BORROW: `clipperRef`, `abandonedRef`: valid during the call
    /// OWN (return): new polygon, or one of the two given, or null; the caller owns it
    private static unionInto(
        accumulated: Polygon2D | null,
        added: Polygon2D | null,
        clipperRef: WeilerAthertonPolygonClipper,
        abandonedRef: boolean[],
    ): Polygon2D | null {
        if (accumulated === null) {
            return added;
        }
        if (added === null) {
            return accumulated;
        }
        /// OWN: handed to `DiscontinuityLocator.sanitized`
        const result = new Polygon2D();
        clipperRef.unionPolygons(accumulated, added, result);
        if (clipperRef.isLastClipAbandoned()) {
            abandonedRef[0] = true;
        }
        return DiscontinuityLocator.sanitized(result);
    }

    /**
    The part of the occluder between the receiver plane and the plane through
    the source vertex parallel to it, projected from the vertex onto the
    receiver, in its frame, clipped to the receiver and counter clockwise.
    False when nothing is left, or when the occluder must face the vertex and
    does not
    */
    /// BORROW: `receiverRef`, `occluderRef`, `pieceRef`: valid during the call
    private static occluderPiece(
        receiverRef: PatchMesh,
        vertex: Vector3Dd,
        occluderRef: PatchMesh,
        requireFacing: boolean,
        tolerance: number,
        pieceRef: Vector2Dd[],
    ): boolean {
        pieceRef.length = 0;
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const patchRef = occluderRef.getFace();
        if (requireFacing && patchRef.getNormal().dotProduct(vertex) + patchRef.getPlaneConstant() <= tolerance) {
            return false;
        }
        const frame = receiverRef.getFrame();
        const normal = frame.getNormal();
        const constant = -normal.dotProduct(frame.getOrigin());
        const vertexDistance = DiscontinuityLocator.planeDistance(normal, constant, vertex);
        const polygon: Vector3Dd[] = [];
        const clipped: Vector3Dd[] = [];
        const between: Vector3Dd[] = [];
        DiscontinuityLocator.patchPolygon(occluderRef, polygon);
        ReentrantPolygonClipper.clipByPlane(polygon, normal, constant, 0.0, clipped);
        ReentrantPolygonClipper.clipByPlane(
            clipped,
            normal.multiply(-1.0),
            -constant + vertexDistance,
            tolerance,
            between,
        );
        if (between.length < 3) {
            return false;
        }
        const projected: Vector2Dd[] = [];
        for (let i = 0; i < between.length; i++) {
            projected.push(frame.toPlane(CentralProjection.project(vertex, between[i]!, normal, constant)));
        }
        PlanarPolygonClipper.makeCounterClockwise(projected);
        PlanarPolygonClipper.clipToConvex(projected, receiverRef.getOutline(), pieceRef);
        return pieceRef.length >= 3;
    }

    /**
    S_v: the union of the occluders projected from the source vertex onto the
    receiver plane, clipped to the receiver, or null when it is empty. Its edges
    are the VE events of the vertex
    */
    /// BORROW: `receiverRef`, `clipperRef`, `abandonedRef`: valid during the call
    /// OWN (return): new polygon, or null; the caller owns it
    private static shadowFromVertex(
        receiverRef: PatchMesh,
        vertex: Vector3Dd,
        occluders: readonly PatchMesh[],
        clipperRef: WeilerAthertonPolygonClipper,
        tolerance: number,
        abandonedRef: boolean[],
    ): Polygon2D | null {
        /// OWN: union of the pieces; returned to the caller, or released here when it has no area
        let shadow: Polygon2D | null = null;
        const onReceiver: Vector2Dd[] = [];
        for (let o = 0; o < occluders.length; o++) {
            if (
                !DiscontinuityLocator.occluderPiece(receiverRef, vertex, occluders[o]!, true, tolerance, onReceiver) ||
                DiscontinuityLocator.isTooThin(onReceiver)
            ) {
                continue;
            }
            /// OWN: handed to `DiscontinuityLocator.sanitized`
            const piece = new Polygon2D();
            PlanarPolygonClipper.setPolygon(onReceiver, piece);
            shadow = DiscontinuityLocator.unionInto(
                shadow,
                DiscontinuityLocator.sanitized(piece),
                clipperRef,
                abandonedRef,
            );
        }
        if (shadow !== null && !PlanarPolygonClipper.hasArea(shadow)) {
            shadow = null;
        }
        return shadow;
    }

    /**
    A region that contains the penumbra and the umbra of the source on the
    receiver: the union, over the occluder patches (convex), of the convex
    hull of the occluder projected from every source vertex in front of the
    receiver, whatever the side the occluder faces. The shadow of a convex
    occluder from any point of the convex hull of the source lies in that
    hull. The union of the vertex shadows S_v alone misses the part of a
    penumbra between them when the source is large or the occluder near. A
    point outside it sees the whole source. Null when empty
    */
    /// BORROW: `receiverRef`, `sourceRef`, `clipperRef`, `abandonedRef`: valid during the call
    /// OWN (return): new polygon, or null; the caller owns it
    private static penumbraOuterBound(
        receiverRef: PatchMesh,
        sourceRef: SourcePolygon,
        occluders: readonly PatchMesh[],
        clipperRef: WeilerAthertonPolygonClipper,
        tolerance: number,
        abandonedRef: boolean[],
    ): Polygon2D | null {
        const frame = receiverRef.getFrame();
        const normal = frame.getNormal();
        const constant = -normal.dotProduct(frame.getOrigin());
        /// OWN: union of the regions; returned to the caller
        let bound: Polygon2D | null = null;
        const piece: Vector2Dd[] = [];
        const points: Vector2Dd[] = [];
        const hull: Vector2Dd[] = [];
        const onReceiver: Vector2Dd[] = [];
        for (let o = 0; o < occluders.length && !abandonedRef[0]; o++) {
            points.length = 0;
            for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
                const vertex = sourceRef.getVertex(i);
                if (
                    DiscontinuityLocator.planeDistance(normal, constant, vertex) > tolerance &&
                    DiscontinuityLocator.occluderPiece(receiverRef, vertex, occluders[o]!, false, tolerance, piece)
                ) {
                    for (let k = 0; k < piece.length; k++) {
                        points.push(piece[k]!);
                    }
                }
            }
            PlanarPolygonClipper.convexHull(points, hull);
            if (hull.length < 3) {
                continue;
            }
            PlanarPolygonClipper.clipToConvex(hull, receiverRef.getOutline(), onReceiver);
            if (onReceiver.length >= 3) {
                /// OWN: handed to `DiscontinuityLocator.sanitized`
                const region = new Polygon2D();
                PlanarPolygonClipper.setPolygon(onReceiver, region);
                bound = DiscontinuityLocator.unionInto(
                    bound,
                    DiscontinuityLocator.sanitized(region),
                    clipperRef,
                    abandonedRef,
                );
            }
        }
        return bound;
    }

    /**
    The edges of the polygon, clipped to the closed penumbra
    */
    /// BORROW: `segmentsRef`: valid during the call
    private static addEdgeSegments(
        polygon: Polygon2D,
        penumbra: Polygon2D,
        model: DiscontinuitySegment,
        tolerance: number,
        segmentsRef: DiscontinuitySegment[],
    ): void {
        const pieces: Vector2Dd[] = [];
        for (let l = 0; l < polygon.getLoops().length; l++) {
            const loop = polygon.getLoops()[l]!.getVertices();
            const n = loop.length;
            if (n < 3) {
                continue;
            }
            for (let i = 0; i < n; i++) {
                pieces.length = 0;
                PlanarPolygonClipper.clipSegmentToClosedPolygon(
                    penumbra,
                    new Vector2Dd(loop[i]!.getX(), loop[i]!.getY()),
                    new Vector2Dd(loop[(i + 1) % n]!.getX(), loop[(i + 1) % n]!.getY()),
                    tolerance,
                    pieces,
                );
                for (let k = 0; k + 1 < pieces.length; k += 2) {
                    segmentsRef.push(model.withEnds(pieces[k]!, pieces[k + 1]!));
                }
            }
        }
    }

    /**
    Rolls the segments of an abandoned pair back and leaves it unclassified
    */
    /// BORROW: `receiverRef`, `sourceRef`, `segmentsRef`: valid during the call
    private static abandonPair(
        receiverRef: PatchMesh,
        sourceRef: SourcePolygon,
        firstSegment: number,
        cause: DiscontinuityTable.UnclassifiedCause,
        segmentsRef: DiscontinuitySegment[],
    ): void {
        while (segmentsRef.length > firstSegment) {
            segmentsRef.pop();
        }
        receiverRef.getDiscontinuitiesForUpdate().setUnclassified(sourceRef.getIndex(), cause);
    }

    /// BORROW: `receiverRef`, `sourceRef`, `meshesRef`, `indexRef`, `clipperRef`, `candidatesRef`, `bufferRef`,
    /// `segmentsRef`: valid during the call
    private static locateSource(
        receiverRef: PatchMesh,
        sourceRef: SourcePolygon,
        meshesRef: readonly PatchMesh[],
        indexRef: OccluderIndex,
        clipperRef: WeilerAthertonPolygonClipper,
        tolerance: number,
        candidatesRef: number[],
        bufferRef: number[],
        segmentsRef: DiscontinuitySegment[],
    ): void {
        const frame = receiverRef.getFrame();
        const normal = frame.getNormal();
        const constant = -normal.dotProduct(frame.getOrigin());
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const receiverPatchRef = receiverRef.getFace();
        if (receiverRef.getSourcePolygonIndex() === sourceRef.getIndex()) {
            return;
        }

        // Facing each other
        let sourceInFront = false;
        for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
            sourceInFront =
                sourceInFront ||
                DiscontinuityLocator.planeDistance(normal, constant, sourceRef.getVertex(i)) > tolerance;
        }
        let receiverInFront = false;
        let boxMinimum = sourceRef.getMinimum();
        let boxMaximum = sourceRef.getMaximum();
        for (let i = 0; i < receiverPatchRef.getNumberOfVertices(); i++) {
            const p = receiverPatchRef.getPosition(i);
            receiverInFront =
                receiverInFront ||
                DiscontinuityLocator.planeDistance(sourceRef.getNormal(), sourceRef.getConstant(), p) > tolerance;
            boxMinimum = new Vector3Dd(
                DiscontinuityLocator.min(boxMinimum.x(), p.x()),
                DiscontinuityLocator.min(boxMinimum.y(), p.y()),
                DiscontinuityLocator.min(boxMinimum.z(), p.z()),
            );
            boxMaximum = new Vector3Dd(
                DiscontinuityLocator.max(boxMaximum.x(), p.x()),
                DiscontinuityLocator.max(boxMaximum.y(), p.y()),
                DiscontinuityLocator.max(boxMaximum.z(), p.z()),
            );
        }
        if (!sourceInFront || !receiverInFront) {
            return;
        }

        // The candidates are the patches whose box meets the box of the source
        // and the receiver (isOccluder rejects the others anyway), in patch order
        indexRef.query(boxMinimum, boxMaximum, tolerance, candidatesRef, bufferRef);
        const shaftNormals: Vector3Dd[] = [];
        const shaftConstants: number[] = [];
        DiscontinuityLocator.shaftPlanes(receiverRef, sourceRef, tolerance, shaftNormals, shaftConstants);
        const occluders: PatchMesh[] = [];
        for (let c = 0; c < candidatesRef.length; c++) {
            /// BORROW: element of `meshesRef`; valid in this function
            const candidateRef = meshesRef[candidatesRef[c]!]!;
            if (
                DiscontinuityLocator.isOccluder(
                    receiverRef,
                    sourceRef,
                    candidateRef,
                    boxMinimum,
                    boxMaximum,
                    tolerance,
                ) &&
                DiscontinuityLocator.insideShaft(candidateRef, shaftNormals, shaftConstants, tolerance)
            ) {
                occluders.push(candidateRef);
            }
        }
        if (occluders.length === 0) {
            return;
        }
        // Budget: the clipping work grows with the occluders; beyond it the pair is left to the shadow rays
        const firstSegment = segmentsRef.length;
        if (occluders.length > DiscontinuityLocator.MAXIMUM_OCCLUDERS_PER_PAIR) {
            DiscontinuityLocator.abandonPair(
                receiverRef,
                sourceRef,
                firstSegment,
                DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS,
                segmentsRef,
            );
            return;
        }

        // S_v of every source vertex in front of the receiver
        const abandoned = [false];
        const shadows: (Polygon2D | null)[] = []; // Null where the vertex sees the whole receiver
        const shadowVertices: number[] = [];
        for (let i = 0; i < sourceRef.getNumberOfVertices() && !abandoned[0]; i++) {
            if (DiscontinuityLocator.planeDistance(normal, constant, sourceRef.getVertex(i)) <= tolerance) {
                continue;
            }
            /// OWN: kept in the list `shadows`; released at the end of this function
            const shadow = DiscontinuityLocator.shadowFromVertex(
                receiverRef,
                sourceRef.getVertex(i),
                occluders,
                clipperRef,
                tolerance,
                abandoned,
            );
            shadows.push(shadow);
            shadowVertices.push(i);
        }

        // Umbra: hidden from every source vertex. Its boundary is made of edges of
        // the S_v, which are VE segments
        let someVertexSeesAll = false;
        for (let k = 0; k < shadows.length; k++) {
            someVertexSeesAll = someVertexSeesAll || shadows[k] === null;
        }
        /// OWN: handed to the new `ShadowRegions`
        let umbra = new Polygon2D();
        if (!abandoned[0] && !someVertexSeesAll && shadows.length > 0) {
            PlanarPolygonClipper.copyPolygon(shadows[0]!, umbra);
            for (let k = 1; k < shadows.length && PlanarPolygonClipper.hasArea(umbra) && !abandoned[0]; k++) {
                /// OWN: handed to `DiscontinuityLocator.sanitized`
                const inner = new Polygon2D();
                /// OWN: released at the end of this function
                const outer = new Polygon2D();
                clipperRef.clipPolygons(shadows[k]!, umbra, inner, outer);
                abandoned[0] = abandoned[0]! || clipperRef.isLastClipAbandoned();
                umbra = DiscontinuityLocator.sanitized(inner) ?? new Polygon2D();
            }
        }
        // The outer boundary of the penumbra, on the safe side
        /// OWN: released at the end of this function
        let all: Polygon2D | null = null;
        if (!abandoned[0]) {
            all = DiscontinuityLocator.penumbraOuterBound(
                receiverRef,
                sourceRef,
                occluders,
                clipperRef,
                tolerance,
                abandoned,
            );
        }

        if (abandoned[0]) {
            receiverRef
                .getDiscontinuitiesForUpdate()
                .setUnclassified(sourceRef.getIndex(), DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);
            return;
        }
        if (all === null) {
            // The occluders cast no shadow on the receiver
            return;
        }

        /// OWN: handed to the new `ShadowRegions`
        const penumbra = new Polygon2D();
        let penumbraAbandoned = false;
        if (PlanarPolygonClipper.hasArea(umbra)) {
            /// OWN: released at the end of this function
            const inner = new Polygon2D();
            /// OWN: handed to `DiscontinuityLocator.sanitized`
            const outer = new Polygon2D();
            clipperRef.clipPolygons(umbra, all, inner, outer);
            penumbraAbandoned = clipperRef.isLastClipAbandoned();
            /// OWN: released at the end of this function
            const clean = DiscontinuityLocator.sanitized(outer);
            if (clean !== null) {
                PlanarPolygonClipper.copyPolygon(clean, penumbra);
            }
        } else {
            PlanarPolygonClipper.copyPolygon(all, penumbra);
        }
        if (penumbraAbandoned) {
            receiverRef
                .getDiscontinuitiesForUpdate()
                .setUnclassified(sourceRef.getIndex(), DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);
            return;
        }

        // VE events: the edges of every S_v in the closed penumbra
        for (let k = 0; k < shadows.length; k++) {
            /// OWN: kept in the list `shadows`; released at the end of this function
            const shadow = shadows[k] ?? null;
            if (shadow !== null) {
                const model = new DiscontinuitySegment(
                    new Vector2Dd(),
                    new Vector2Dd(),
                    DiscontinuitySegment.Type.VE,
                    sourceRef.getLevel(),
                    sourceRef.getIndex(),
                    shadowVertices[k]!,
                );
                DiscontinuityLocator.addEdgeSegments(shadow, penumbra, model, tolerance, segmentsRef);
            }
        }

        // EV events: the source projected through every occluder vertex between it and the receiver
        const pieces: Vector2Dd[] = [];
        for (let o = 0; o < occluders.length; o++) {
            /// BORROW: result of `PatchMesh.getFace`; valid in this function
            const patchRef = occluders[o]!.getFace();
            const model = new DiscontinuitySegment(
                new Vector2Dd(),
                new Vector2Dd(),
                DiscontinuitySegment.Type.EV,
                sourceRef.getLevel(),
                sourceRef.getIndex(),
                occluders[o]!.getIndex(),
            );
            for (let j = 0; j < patchRef.getNumberOfVertices(); j++) {
                const w = patchRef.getPosition(j);
                const wDistance = DiscontinuityLocator.planeDistance(normal, constant, w);
                if (
                    wDistance <= tolerance ||
                    DiscontinuityLocator.planeDistance(sourceRef.getNormal(), sourceRef.getConstant(), w) <= tolerance
                ) {
                    continue;
                }
                let sourceBeyond = true;
                for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
                    sourceBeyond =
                        sourceBeyond &&
                        DiscontinuityLocator.planeDistance(normal, constant, sourceRef.getVertex(i)) >
                            wDistance + tolerance;
                }
                if (!sourceBeyond) {
                    continue;
                }
                for (let i = 0; i < sourceRef.getNumberOfVertices(); i++) {
                    const a = frame.toPlane(CentralProjection.project(sourceRef.getVertex(i), w, normal, constant));
                    const b = frame.toPlane(
                        CentralProjection.project(sourceRef.getVertex(sourceRef.nextInLoop(i)), w, normal, constant),
                    );
                    if (!PlanarPolygonClipper.clipSegmentToConvex(receiverRef.getOutline(), a, b, 0.0)) {
                        continue;
                    }
                    pieces.length = 0;
                    PlanarPolygonClipper.clipSegmentToClosedPolygon(penumbra, a, b, tolerance, pieces);
                    for (let k = 0; k + 1 < pieces.length; k += 2) {
                        segmentsRef.push(model.withEnds(pieces[k]!, pieces[k + 1]!));
                    }
                }
            }
            // Budget: the segments of the pair
            if (segmentsRef.length - firstSegment > DiscontinuityLocator.MAXIMUM_EVENT_SEGMENTS_PER_PAIR) {
                DiscontinuityLocator.abandonPair(
                    receiverRef,
                    sourceRef,
                    firstSegment,
                    DiscontinuityTable.UnclassifiedCause.TOO_MANY_SEGMENTS,
                    segmentsRef,
                );
                return;
            }
        }

        receiverRef.getDiscontinuitiesForUpdate().setRegions(sourceRef.getIndex(), new ShadowRegions(umbra, penumbra));
    }

    /**
    Drops the degenerate segments and the ones on the patch boundary, merges the
    collinear overlapping ones (keeping the data of the first in canonical
    order) and sorts them in canonical order
    */
    /// BORROW: `receiverRef`, `segmentsRef`: valid during the call
    private static finish(receiverRef: PatchMesh, tolerance: number, segmentsRef: DiscontinuitySegment[]): void {
        let kept: DiscontinuitySegment[] = [];
        for (let i = 0; i < segmentsRef.length; i++) {
            const s = segmentsRef[i]!;
            let a = s.getStart();
            let b = s.getEnd();
            if (b.x() < a.x() || (b.x() === a.x() && b.y() < a.y())) {
                const t = a;
                a = b;
                b = t;
            }
            if (
                b.subtract(a).length() <= tolerance ||
                PlanarPolygonClipper.liesOnConvexBoundary(receiverRef.getOutline(), a, b, tolerance)
            ) {
                continue;
            }
            kept.push(s.withEnds(a, b));
        }

        // Sweep in the order of the smaller x: a segment absorbs the later ones on its line that overlap it
        // (they start before its end), until none is left; the absorbed ones are marked, not removed
        DiscontinuityLocator.sortSegments(kept, true);
        const removed: boolean[] = [];
        for (let i = 0; i < kept.length; i++) {
            removed.push(false);
        }
        for (let i = 0; i < kept.length; i++) {
            if (removed[i]) {
                continue;
            }
            let merged = true;
            while (merged) {
                merged = false;
                const a = kept[i]!.getStart();
                const d = kept[i]!.getEnd().subtract(a);
                const length = d.length();
                const u = d.multiply(1.0 / length);
                const reach = kept[i]!.getEnd().x() + tolerance;
                for (let j = i + 1; j < kept.length && kept[j]!.getStart().x() <= reach; j++) {
                    if (removed[j]) {
                        continue;
                    }
                    const p = kept[j]!.getStart().subtract(a);
                    const q = kept[j]!.getEnd().subtract(a);
                    if (
                        Math.abs(u.x() * p.y() - u.y() * p.x()) > tolerance ||
                        Math.abs(u.x() * q.y() - u.y() * q.x()) > tolerance
                    ) {
                        continue;
                    }
                    const tp = u.x() * p.x() + u.y() * p.y();
                    const tq = u.x() * q.x() + u.y() * q.y();
                    const lo = DiscontinuityLocator.min(tp, tq);
                    const hi = DiscontinuityLocator.max(tp, tq);
                    if (lo > length + tolerance || hi < -tolerance) {
                        continue;
                    }
                    const startParameter = DiscontinuityLocator.min(0.0, lo);
                    const endParameter = DiscontinuityLocator.max(length, hi);
                    const first = kept[i]!.compareTo(kept[j]!) <= 0 ? kept[i]! : kept[j]!;
                    const joined = first.withEnds(a.add(u.multiply(startParameter)), a.add(u.multiply(endParameter)));
                    kept[i] = joined;
                    removed[j] = true;
                    merged = true;
                    break;
                }
            }
        }
        const compact: DiscontinuitySegment[] = [];
        for (let i = 0; i < kept.length; i++) {
            if (!removed[i]) {
                compact.push(kept[i]!);
            }
        }

        // Canonical order
        DiscontinuityLocator.sortSegments(compact, false);
        kept = compact;
        segmentsRef.length = 0;
        for (let i = 0; i < kept.length; i++) {
            segmentsRef.push(kept[i]!);
        }
    }

    private static precedes(a: DiscontinuitySegment, b: DiscontinuitySegment, byStartX: boolean): boolean {
        if (byStartX && a.getStart().x() !== b.getStart().x()) {
            return a.getStart().x() < b.getStart().x();
        }
        return a.compareTo(b) < 0;
    }

    /**
    Stable merge sort, by the x of the start then the canonical order, or by
    the canonical order only
    */
    /// BORROW: `segmentsRef`: valid during the call
    private static sortSegments(segmentsRef: DiscontinuitySegment[], byStartX: boolean): void {
        const n = segmentsRef.length;
        const buffer: DiscontinuitySegment[] = segmentsRef.slice();
        /// BORROW: parameter `segmentsRef`, `toRef`; valid in this function
        let fromRef = segmentsRef;
        /// BORROW: `swapRef`, `buffer`; valid in this function
        let toRef = buffer;
        for (let width = 1; width < n; width *= 2) {
            for (let low = 0; low < n; low += 2 * width) {
                const middle = low + width < n ? low + width : n;
                const high = low + 2 * width < n ? low + 2 * width : n;
                let i = low;
                let j = middle;
                for (let k = low; k < high; k++) {
                    if (
                        i < middle &&
                        (j >= high || !DiscontinuityLocator.precedes(fromRef[j]!, fromRef[i]!, byStartX))
                    ) {
                        toRef[k] = fromRef[i++]!;
                    } else {
                        toRef[k] = fromRef[j++]!;
                    }
                }
            }
            /// BORROW: `fromRef`; valid in this function
            const swapRef = fromRef;
            fromRef = toRef;
            toRef = swapRef;
        }
        if (fromRef !== segmentsRef) {
            for (let i = 0; i < n; i++) {
                segmentsRef[i] = fromRef[i]!;
            }
        }
    }

    /**
    @param indexRef the boxes of the meshes, in their order
    @param withEvents false: the contact lines only
    */
    /// BORROW: `receiverRef`, `meshesRef`, `sourcesRef`, `indexRef`, `clipperRef`: valid during the call
    public static locate(
        receiverRef: PatchMesh,
        meshesRef: readonly PatchMesh[],
        sourcesRef: readonly SourcePolygon[],
        indexRef: OccluderIndex,
        withEvents: boolean,
        clipperRef: WeilerAthertonPolygonClipper,
    ): void {
        const tolerance = DiscontinuityLocator.RELATIVE_TOLERANCE * receiverRef.getSize();
        const segments: DiscontinuitySegment[] = [];
        const candidates: number[] = [];
        const buffer: number[] = [];
        DiscontinuityLocator.addContactSegments(
            receiverRef,
            meshesRef,
            indexRef,
            tolerance,
            candidates,
            buffer,
            segments,
        );
        if (withEvents) {
            for (let s = 0; s < sourcesRef.length; s++) {
                DiscontinuityLocator.locateSource(
                    receiverRef,
                    sourcesRef[s]!,
                    meshesRef,
                    indexRef,
                    clipperRef,
                    tolerance,
                    candidates,
                    buffer,
                    segments,
                );
            }
        }
        DiscontinuityLocator.finish(receiverRef, tolerance, segments);
        receiverRef.getDiscontinuitiesForUpdate().setSegments(segments);
    }
}
