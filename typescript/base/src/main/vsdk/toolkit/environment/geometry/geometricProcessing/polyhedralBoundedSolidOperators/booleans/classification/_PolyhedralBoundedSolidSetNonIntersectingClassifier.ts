//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../../../java/lang/Double.js";
import { StringBuilder } from "../../../../../../../../java/lang/StringBuilder.js";
import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Collections } from "../../../../../../../../java/util/Collections.js";
import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "../../../../Geometry.js";
import { Ray } from "../../../../element/Ray.js";
import { InfinitePlane } from "../../../../surface/InfinitePlane.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidFaceGeometry } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.js";
import { PolyhedralBoundedSolidGeometricValidator } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import { _PolyhedralBoundedSolidSetOperator } from "../_PolyhedralBoundedSolidSetOperator.js";
import { _PolyhedralBoundedSolidInteriorOverlap } from "./_PolyhedralBoundedSolidInteriorOverlap.js";

/**
Containment of points and shells, and contacts of area, for the set
operations: what decides a part of a solid that no intersection curve
crosses ([MANT1988] Sec. 15.4).
*/
export class _PolyhedralBoundedSolidSetNonIntersectingClassifier extends _PolyhedralBoundedSolidOperator {
    private constructor() {
        super();
    }

    /**
    Lamina policy for the intersection of solids that share part of a face
    and nothing else (STACKED_BLOCKS): the shared part is returned as
    laminae, zero volume, valid and easy to display, not as the regularised
    empty set. A contact whose area is below the collapsed face threshold
    gives no lamina: a collapsed lamina is not a valid result (see
    _GeometricCollapsedLaminaStrategy).

    <p>The laminae are an addition to the regularised answer, so they are
    given only when they are a valid solid. `outResRef` stays empty when a
    shared part is not the intersection of two convex faces, or when two
    laminae touch each other.</p>

    <p>This is part of the "no intersections found" resolution of the
    pipeline ([MANT1988] 15.4).</p>
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `outResRef`: valid during the call
    public static appendContactLaminae(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        outResRef: PolyhedralBoundedSolid,
    ): void {
        let laminae: PolyhedralBoundedSolid = new PolyhedralBoundedSolid();
        let i: number;
        let j: number;

        for (i = 0; i < inSolidARef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let faceARef: _PolyhedralBoundedSolidFace = inSolidARef.getPolygonsList().get(i)!;
            for (j = 0; j < inSolidBRef.getPolygonsList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let faceBRef: _PolyhedralBoundedSolidFace = inSolidBRef.getPolygonsList().get(j)!;
                if (
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.coplanarFaces(faceARef, faceBRef) ||
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.partialCoplanarFaceAreaOverlap(
                        faceARef,
                        faceBRef,
                    )
                ) {
                    continue;
                }
                if (
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.isConvex(faceARef) ||
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.isConvex(faceBRef)
                ) {
                    return;
                }
                let polygon: ArrayList<Vector3Dd> =
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.coplanarFaceIntersectionPolygon(
                        faceARef,
                        faceBRef,
                    );
                if (
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.polygonArea(polygon) >=
                    PolyhedralBoundedSolidGeometricValidator.collapsedFaceAreaThreshold(
                        _PolyhedralBoundedSolidOperator.numericContext,
                    )
                ) {
                    laminae.merge(_PolyhedralBoundedSolidSetNonIntersectingClassifier.createLaminaFromPolygon(polygon));
                }
            }
        }
        if (
            laminae.getPolygonsList().size() > 0 &&
            _PolyhedralBoundedSolidSetOperator.findNonManifoldContact(laminae) === null &&
            PolyhedralBoundedSolidGeometricValidator.validateFaceIntersectionsStrict(laminae, new StringBuilder())
        ) {
            outResRef.merge(laminae);
        }
    }

    /** True for a face with one loop that turns only to the left. */
    /// BORROW: `faceRef`: valid during the call
    private static isConvex(faceRef: _PolyhedralBoundedSolidFace): boolean {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let loopRef: _PolyhedralBoundedSolidLoop = faceRef.getBoundariesList().get(0)!;
        let normal: Vector3Dd = faceRef.getContainingPlane()!.getNormal();
        let i: number;

        if (faceRef.getBoundariesList().size() !== 1) {
            return false;
        }
        for (i = 0; i < loopRef.getHalfEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge = loopRef.getHalfEdgesList().get(i)!;
            let p: Vector3Dd = heRef.getStartingVertex().getPosition();
            let previous: Vector3Dd = heRef.previous()!.getStartingVertex().getPosition();
            let next: Vector3Dd = heRef.next()!.getStartingVertex().getPosition();
            let incoming: Vector3Dd = p.subtract(previous);
            if (
                incoming.crossProduct(next.subtract(p)).dotProduct(normal) <
                -_PolyhedralBoundedSolidOperator.numericContext.bigEpsilon() * incoming.length()
            ) {
                return false;
            }
        }
        return true;
    }

    /**
    Precomputes the containing plane and the bounding box of every face of
    `solidRef`, indexed by face position. Point classification tests many
    points against the same unmutated solid, so computing each plane once
    (instead of once per point per face) removes the dominant
    Newell/tolerance-context recompute from the hot path, and the box skips
    the point-in-face test for points far from the face (Stage G). The
    returned array is only valid while `solidRef` is not mutated.
    */
    /// BORROW: `solidRef`: valid during the call
    private static precomputeFacePlanes(solidRef: PolyhedralBoundedSolid | null): PolyhedralBoundedSolidFaceGeometry[] {
        if (solidRef === null) {
            return [];
        }
        return PolyhedralBoundedSolidFaceGeometry.of(solidRef);
    }

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    /// BORROW: `solidRef`: valid during the call
    public static classifyPointAgainstSolid(
        solidRef: PolyhedralBoundedSolid | null,
        facePlanes: PolyhedralBoundedSolidFaceGeometry[],
        point: Vector3Dd,
        surfaceTolerance = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
    ): number {
        let i: number;
        let j: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let faceRef: _PolyhedralBoundedSolidFace;
        let eps = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();
        let insideVotes = 0;
        let outsideVotes = 0;

        if (solidRef === null || solidRef.getPolygonsList().size() < 1) {
            return Geometry.OUTSIDE;
        }

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            faceRef = solidRef.getPolygonsList().get(i)!;
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
            let facePlaneRef: InfinitePlane = facePlanes[i]!.getPlane()!;
            if (facePlaneRef === null) {
                continue;
            }
            if (
                Math.abs(facePlaneRef.pointDistance(point)) <= surfaceTolerance &&
                !facePlanes[i]!.projectionExcludes(point, surfaceTolerance) &&
                faceRef.testPointInside(point, surfaceTolerance, facePlaneRef) !== Geometry.OUTSIDE
            ) {
                return Geometry.LIMIT;
            }
        }

        let dirs: Vector3Dd[] = [
            new Vector3Dd(1.0, 0.371, 0.137),
            new Vector3Dd(0.193, 1.0, 0.417),
            new Vector3Dd(0.217, 0.173, 1.0),
        ];

        for (j = 0; j < dirs.length; j++) {
            let hits = 0;
            let ambiguous = false;
            let distances: ArrayList<number> = new ArrayList<number>();
            let ray: Ray = new Ray(point, dirs[j]!);

            for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
                faceRef = solidRef.getPolygonsList().get(i)!;
                /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
                let facePlaneRef: InfinitePlane = facePlanes[i]!.getPlane()!;
                if (facePlaneRef === null) {
                    ambiguous = true;
                    break;
                }
                let rayHit: Ray = new Ray(ray);
                /// OWN: released at the end of this function
                let hit: Ray = facePlaneRef.doIntersectionFirstHit(rayHit)!;
                if (hit === null) {
                    continue;
                }
                if (hit.getT() <= eps) {
                    continue;
                }

                let pi: Vector3Dd = hit.getOrigin().add(hit.getDirection().multiply(hit.getT()));
                if (facePlanes[i]!.projectionExcludes(pi, eps)) {
                    continue;
                }
                let status = faceRef.testPointInside(pi, eps, facePlaneRef);
                if (status === Geometry.LIMIT) {
                    ambiguous = true;
                    break;
                }
                if (status === Geometry.INSIDE) {
                    let duplicated = false;
                    let k: number;
                    for (k = 0; k < distances.size(); k++) {
                        if (Math.abs(distances.get(k) - hit.getT()) <= eps) {
                            duplicated = true;
                            break;
                        }
                    }
                    if (!duplicated) {
                        distances.add(hit.getT());
                        hits++;
                    }
                }
            }

            if (!ambiguous) {
                if (hits % 2 === 1) {
                    insideVotes++;
                } else {
                    outsideVotes++;
                }
            }
        }

        if (insideVotes > outsideVotes) {
            return Geometry.INSIDE;
        }
        if (outsideVotes > insideVotes) {
            return Geometry.OUTSIDE;
        }
        return Geometry.LIMIT;
    }

    /**
    Witness test used to tell a right empty result from a lost solid
    (Fable5.2Analysis.md Stage F step 4): true when some point is interior
    to both solids, so their intersection cannot be empty. The operands
    must be intact (not consumed by a set operation).
    @internal Java package-private.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call
    public static interiorsOverlap(solidARef: PolyhedralBoundedSolid, solidBRef: PolyhedralBoundedSolid): boolean {
        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidARef, solidBRef),
        );
        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.hasConfirmedInteriorOverlap(solidARef, solidBRef);
    }

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidARef` lies strictly outside `solidBRef`. A boundary point of A
    outside B has interior points of A around it that are outside B, so
    A \ B cannot be empty. (The converse does not hold, so a false answer
    proves nothing.)
    @internal Java package-private.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call
    public static hasBoundaryPointOutside(
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
    ): boolean {
        let i: number;

        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidARef, solidBRef),
        );
        const planesB = _PolyhedralBoundedSolidSetNonIntersectingClassifier.precomputeFacePlanes(solidBRef);
        for (i = 0; i < solidARef.getVerticesList().size(); i++) {
            if (
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                    solidBRef,
                    planesB,
                    solidARef.getVerticesList().get(i)!.getPosition(),
                ) === Geometry.OUTSIDE
            ) {
                return true;
            }
        }
        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.someFaceWitnessIsOutside(
            solidARef,
            solidBRef,
            planesB,
        );
    }

    /**
    True when some point is strictly inside both solids. Decided from the
    boundaries by `_PolyhedralBoundedSolidInteriorOverlap`, without
    sampling.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call
    private static hasConfirmedInteriorOverlap(
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
    ): boolean {
        return _PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(solidARef, solidBRef);
    }

    /// BORROW: `solidARef`, `solidBRef`: valid during the call
    private static someFaceWitnessIsOutside(
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
        planesB: PolyhedralBoundedSolidFaceGeometry[],
    ): boolean {
        let i: number;

        for (i = 0; i < solidARef.getPolygonsList().size(); i++) {
            const witness = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(
                solidARef.getPolygonsList().get(i)!,
            );
            if (
                witness !== null &&
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                    solidBRef,
                    planesB,
                    witness,
                ) === Geometry.OUTSIDE
            ) {
                return true;
            }
        }
        return false;
    }

    /**
    A point strictly inside the face: the centroid of the first triangle of
    consecutive outer-loop vertices whose centroid the face classifies as
    INSIDE (holes and concave corners are rejected by that test).
    @return the witness, or null when no such triangle exists
    @internal Java package-private.
    */
    /// BORROW: `faceRef`: valid during the call
    public static faceInteriorWitness(faceRef: _PolyhedralBoundedSolidFace | null): Vector3Dd | null {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let loopRef: _PolyhedralBoundedSolidLoop | null;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, `n1Ref`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge;
        /// OWN: released at the end of this function
        let plane: InfinitePlane | null;
        const eps = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();

        if (faceRef === null || faceRef.getBoundariesList().size() < 1) {
            return null;
        }
        plane = faceRef.getContainingPlane();
        loopRef = faceRef.getBoundariesList().get(0);
        if (plane === null || loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
            return null;
        }
        heRef = loopRef.getBoundaryStartHalfEdge()!;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            const n1Ref = heRef.next();
            if (n1Ref === null || n1Ref.next() === null) {
                return null;
            }
            const c = heRef
                .getStartingVertex()
                .getPosition()
                .add(n1Ref.getStartingVertex().getPosition())
                .add(n1Ref.next()!.getStartingVertex().getPosition())
                .multiply(1.0 / 3.0);
            if (faceRef.testPointInside(c, eps, plane) === Geometry.INSIDE) {
                return c;
            }
            heRef = n1Ref;
        } while (heRef !== loopRef.getBoundaryStartHalfEdge());
        return null;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static coplanarFaces(
        faceARef: _PolyhedralBoundedSolidFace | null,
        faceBRef: _PolyhedralBoundedSolidFace | null,
    ): boolean {
        if (faceARef === null || faceBRef === null) {
            return false;
        }
        /// OWN: released at the end of this function
        const planeA = faceARef.getContainingPlane();
        /// OWN: released at the end of this function
        const planeB = faceBRef.getContainingPlane();
        if (planeA === null || planeB === null) {
            return false;
        }
        if (
            !PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                planeA.getNormal(),
                planeB.getNormal(),
                _PolyhedralBoundedSolidOperator.numericContext,
            )
        ) {
            return false;
        }
        if (
            faceBRef.getBoundariesList().size() < 1 ||
            faceBRef.getBoundariesList().get(0)!.getBoundaryStartHalfEdge() === null
        ) {
            return false;
        }

        return (
            Math.abs(
                planeA.pointDistance(
                    faceBRef.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition(),
                ),
            ) <= _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()
        );
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static partialCoplanarFaceAreaOverlap(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
    ): boolean {
        if (
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceHasInteriorVertexOrEdgeMidpoint(
                faceARef,
                faceBRef,
            ) ||
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceHasInteriorVertexOrEdgeMidpoint(faceBRef, faceARef)
        ) {
            return true;
        }

        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceBoundariesCrossProperly(faceARef, faceBRef);
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static coplanarFaceIntersectionPolygon(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
    ): ArrayList<Vector3Dd> {
        const points = new ArrayList<Vector3Dd>();
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendFaceVerticesInsideOther(points, faceARef, faceBRef);
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendFaceVerticesInsideOther(points, faceBRef, faceARef);
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendBoundaryIntersections(points, faceARef, faceBRef);
        const planeNormalA = faceARef.getContainingPlane()!.getNormal();
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.sortCoplanarPolygon(points, planeNormalA);

        if (
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.coplanarPolygonAreaMagnitude(points, planeNormalA) <=
            _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon() *
                _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()
        ) {
            points.clear();
        }

        return points;
    }

    /// BORROW: `sourceRef`, `targetRef`: valid during the call
    private static appendFaceVerticesInsideOther(
        points: ArrayList<Vector3Dd>,
        sourceRef: _PolyhedralBoundedSolidFace,
        targetRef: _PolyhedralBoundedSolidFace,
    ): void {
        let i: number;

        for (i = 0; i < sourceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = sourceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            let startRef: _PolyhedralBoundedSolidHalfEdge;
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null;

            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge()!;
            heRef = startRef;
            do {
                if (
                    targetRef.testPointInside(
                        heRef!.getStartingVertex().getPosition(),
                        _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                    ) !== Geometry.OUTSIDE
                ) {
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendUniquePoint(
                        points,
                        heRef!.getStartingVertex().getPosition(),
                    );
                }
                heRef = heRef!.next();
            } while (heRef !== null && heRef !== startRef);
        }
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static appendBoundaryIntersections(
        points: ArrayList<Vector3Dd>,
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
    ): void {
        let i: number;
        let j: number;
        const dominantCoordinate =
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.dominantCoordinateForFace(faceARef);

        for (i = 0; i < faceARef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopARef = faceARef.getBoundariesList().get(i);
            if (loopARef === null) {
                continue;
            }
            for (j = 0; j < faceBRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopBRef = faceBRef.getBoundariesList().get(j);
                if (loopBRef !== null) {
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendLoopIntersections(
                        points,
                        loopARef,
                        loopBRef,
                        dominantCoordinate,
                    );
                }
            }
        }
    }

    /// BORROW: `loopARef`, `loopBRef`: valid during the call
    private static appendLoopIntersections(
        points: ArrayList<Vector3Dd>,
        loopARef: _PolyhedralBoundedSolidLoop,
        loopBRef: _PolyhedralBoundedSolidLoop,
        dominantCoordinate: number,
    ): void {
        let i: number;
        let j: number;

        for (i = 0; i < loopARef.getHalfEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const heARef = loopARef.getHalfEdgesList().get(i);
            if (heARef === null || heARef.next() === null) {
                continue;
            }
            for (j = 0; j < loopBRef.getHalfEdgesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const heBRef = loopBRef.getHalfEdgesList().get(j);
                if (heBRef === null || heBRef.next() === null) {
                    continue;
                }
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendSegmentIntersection(
                    points,
                    heARef,
                    heBRef,
                    dominantCoordinate,
                );
            }
        }
    }

    /// BORROW: `heARef`, `heBRef`: valid during the call
    private static appendSegmentIntersection(
        points: ArrayList<Vector3Dd>,
        heARef: _PolyhedralBoundedSolidHalfEdge,
        heBRef: _PolyhedralBoundedSolidHalfEdge,
        dominantCoordinate: number,
    ): void {
        const a1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heARef.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const a2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heARef.next()!.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const b1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heBRef.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const b2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heBRef.next()!.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        let den: number;
        let t: number;
        let da: Vector2Dd;
        let db: Vector2Dd;
        let ba: Vector2Dd;

        if (!_PolyhedralBoundedSolidSetNonIntersectingClassifier.segmentsCrossProperly2D(a1, a2, b1, b2)) {
            return;
        }

        da = new Vector2Dd(a2.x() - a1.x(), a2.y() - a1.y());
        db = new Vector2Dd(b2.x() - b1.x(), b2.y() - b1.y());
        ba = new Vector2Dd(b1.x() - a1.x(), b1.y() - a1.y());
        den = _PolyhedralBoundedSolidSetNonIntersectingClassifier.cross2D(da, db);
        if (Math.abs(den) <= _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()) {
            return;
        }

        t = _PolyhedralBoundedSolidSetNonIntersectingClassifier.cross2D(ba, db) / den;
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendUniquePoint(
            points,
            heARef
                .getStartingVertex()
                .getPosition()
                .add(
                    heARef
                        .next()!
                        .getStartingVertex()
                        .getPosition()
                        .subtract(heARef.getStartingVertex().getPosition())
                        .multiply(t),
                ),
        );
    }

    private static cross2D(a: Vector2Dd, b: Vector2Dd): number {
        return a.x() * b.y() - a.y() * b.x();
    }

    private static appendUniquePoint(points: ArrayList<Vector3Dd>, point: Vector3Dd): void {
        let i: number;

        for (i = 0; i < points.size(); i++) {
            if (
                PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    points.get(i),
                    point,
                    _PolyhedralBoundedSolidOperator.numericContext,
                )
            ) {
                return;
            }
        }
        points.add(new Vector3Dd(point));
    }

    private static sortCoplanarPolygon(points: ArrayList<Vector3Dd>, normal: Vector3Dd): void {
        let center: Vector3Dd;
        let u: Vector3Dd;
        let v: Vector3Dd;
        let n: Vector3Dd;
        let i: number;

        if (points.size() < 3) {
            return;
        }

        center = new Vector3Dd();
        for (i = 0; i < points.size(); i++) {
            center = center.add(points.get(i));
        }
        center = center.multiply(1.0 / points.size());

        n = new Vector3Dd(normal).normalized();
        u = points.get(0).subtract(center);
        if (u.length() <= _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()) {
            return;
        }
        u = u.normalized();
        v = n.crossProduct(u).normalized();

        const sortCenter = center;
        const sortU = u;
        const sortV = v;
        Collections.sort(points, {
            compare: (p1: Vector3Dd, p2: Vector3Dd): number => {
                const d1 = p1.subtract(sortCenter);
                const d2 = p2.subtract(sortCenter);
                const a1 = Math.atan2(d1.dotProduct(sortV), d1.dotProduct(sortU));
                const a2 = Math.atan2(d2.dotProduct(sortV), d2.dotProduct(sortU));
                return Double.compare(a1, a2);
            },
        });
    }

    private static coplanarPolygonAreaMagnitude(points: ArrayList<Vector3Dd>, normal: Vector3Dd): number {
        let accumulator: Vector3Dd;
        let i: number;

        if (points.size() < 3) {
            return 0.0;
        }

        accumulator = new Vector3Dd();
        for (i = 0; i < points.size(); i++) {
            const p = points.get(i);
            const q = points.get((i + 1) % points.size());
            accumulator = accumulator.add(p.crossProduct(q));
        }

        return Math.abs(accumulator.dotProduct(normal.normalized())) * 0.5;
    }

    private static polygonArea(points: ArrayList<Vector3Dd>): number {
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        let i: number;

        for (i = 0; i < points.size(); i++) {
            const p = points.get(i);
            const q = points.get((i + 1) % points.size());
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
        }
        return 0.5 * Math.sqrt(nx * nx + ny * ny + nz * nz);
    }

    /// OWN (return): new solid; the caller owns it
    private static createLaminaFromPolygon(points: ArrayList<Vector3Dd>): PolyhedralBoundedSolid {
        /// OWN: returned to the caller
        let solid: PolyhedralBoundedSolid;
        let i: number;

        solid = new PolyhedralBoundedSolid();
        if (points.size() < 3) {
            return solid;
        }

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, points.get(0), 1, 1);
        for (i = 1; i < points.size(); i++) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1, points.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, points.size(), 1, 2);
        return solid;
    }

    /// BORROW: `sourceRef`, `targetRef`: valid during the call
    private static faceHasInteriorVertexOrEdgeMidpoint(
        sourceRef: _PolyhedralBoundedSolidFace,
        targetRef: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;

        for (i = 0; i < sourceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = sourceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            let startRef: _PolyhedralBoundedSolidHalfEdge;
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef: _PolyhedralBoundedSolidHalfEdge | null;

            if (loopRef === null || loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge()!;
            heRef = startRef;
            do {
                if (
                    targetRef.testPointInside(
                        heRef!.getStartingVertex().getPosition(),
                        _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                    ) === Geometry.INSIDE
                ) {
                    return true;
                }
                if (heRef!.next() !== null) {
                    const midpoint = heRef!
                        .getStartingVertex()
                        .getPosition()
                        .add(
                            heRef!
                                .next()!
                                .getStartingVertex()
                                .getPosition()
                                .subtract(heRef!.getStartingVertex().getPosition())
                                .multiply(0.5),
                        );
                    if (
                        targetRef.testPointInside(
                            midpoint,
                            _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                        ) === Geometry.INSIDE
                    ) {
                        return true;
                    }
                }
                heRef = heRef!.next();
            } while (heRef !== null && heRef !== startRef);
        }

        return false;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call
    private static faceBoundariesCrossProperly(
        faceARef: _PolyhedralBoundedSolidFace,
        faceBRef: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;
        let j: number;
        const dominantCoordinate =
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.dominantCoordinateForFace(faceARef);

        for (i = 0; i < faceARef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopARef = faceARef.getBoundariesList().get(i);
            if (loopARef === null) {
                continue;
            }
            for (j = 0; j < faceBRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopBRef = faceBRef.getBoundariesList().get(j);
                if (
                    loopBRef !== null &&
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.loopsCrossProperly(
                        loopARef,
                        loopBRef,
                        dominantCoordinate,
                    )
                ) {
                    return true;
                }
            }
        }

        return false;
    }

    /// BORROW: `loopARef`, `loopBRef`: valid during the call
    private static loopsCrossProperly(
        loopARef: _PolyhedralBoundedSolidLoop,
        loopBRef: _PolyhedralBoundedSolidLoop,
        dominantCoordinate: number,
    ): boolean {
        let i: number;
        let j: number;

        for (i = 0; i < loopARef.getHalfEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const heARef = loopARef.getHalfEdgesList().get(i);
            if (heARef === null || heARef.next() === null) {
                continue;
            }
            const a1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                heARef.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                heARef.next()!.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = 0; j < loopBRef.getHalfEdgesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const heBRef = loopBRef.getHalfEdgesList().get(j);
                if (heBRef === null || heBRef.next() === null) {
                    continue;
                }
                const b1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                    heBRef.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                    heBRef.next()!.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                if (_PolyhedralBoundedSolidSetNonIntersectingClassifier.segmentsCrossProperly2D(a1, a2, b1, b2)) {
                    return true;
                }
            }
        }

        return false;
    }

    /// BORROW: `faceRef`: valid during the call
    private static dominantCoordinateForFace(faceRef: _PolyhedralBoundedSolidFace): number {
        const n = faceRef.getContainingPlane()!.getNormal();

        if (Math.abs(n.x()) >= Math.abs(n.y()) && Math.abs(n.x()) >= Math.abs(n.z())) {
            return 1;
        }
        if (Math.abs(n.y()) >= Math.abs(n.x()) && Math.abs(n.y()) >= Math.abs(n.z())) {
            return 2;
        }
        return 3;
    }

    private static projectPointTo2D(inPoint: Vector3Dd, dominantCoordinate: number): Vector2Dd {
        if (dominantCoordinate === 1) {
            return new Vector2Dd(inPoint.y(), inPoint.z());
        }
        if (dominantCoordinate === 2) {
            return new Vector2Dd(inPoint.x(), inPoint.z());
        }
        return new Vector2Dd(inPoint.x(), inPoint.y());
    }

    private static orientation2D(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd): number {
        return (b.x() - a.x()) * (c.y() - a.y()) - (b.y() - a.y()) * (c.x() - a.x());
    }

    private static segmentsCrossProperly2D(a1: Vector2Dd, a2: Vector2Dd, b1: Vector2Dd, b2: Vector2Dd): boolean {
        const o1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.orientation2D(a1, a2, b1);
        const o2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.orientation2D(a1, a2, b2);
        const o3 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.orientation2D(b1, b2, a1);
        const o4 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.orientation2D(b1, b2, a2);
        let tolerance = PolyhedralBoundedSolidNumericPolicy.orientationTolerance2D(
            a1,
            a2,
            b1,
            _PolyhedralBoundedSolidOperator.numericContext,
        );

        tolerance = Math.max(
            tolerance,
            PolyhedralBoundedSolidNumericPolicy.orientationTolerance2D(
                a1,
                a2,
                b2,
                _PolyhedralBoundedSolidOperator.numericContext,
            ),
        );
        tolerance = Math.max(
            tolerance,
            PolyhedralBoundedSolidNumericPolicy.orientationTolerance2D(
                b1,
                b2,
                a1,
                _PolyhedralBoundedSolidOperator.numericContext,
            ),
        );
        tolerance = Math.max(
            tolerance,
            PolyhedralBoundedSolidNumericPolicy.orientationTolerance2D(
                b1,
                b2,
                a2,
                _PolyhedralBoundedSolidOperator.numericContext,
            ),
        );

        return (
            ((o1 > tolerance && o2 < -tolerance) || (o1 < -tolerance && o2 > tolerance)) &&
            ((o3 > tolerance && o4 < -tolerance) || (o3 < -tolerance && o4 > tolerance))
        );
    }
}
