//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../../../java/lang/Double.js";
import { StringBuilder } from "../../../../../../../../java/lang/StringBuilder.js";
import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Collections } from "../../../../../../../../java/util/Collections.js";
import { Vector2Dd } from "../../../../../../common/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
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
    given only when they are a valid solid. `outRes` stays empty when a
    shared part is not the intersection of two convex faces, or when two
    laminae touch each other.</p>

    <p>This is part of the "no intersections found" resolution of the
    pipeline ([MANT1988] 15.4).</p>
    */
    public static appendContactLaminae(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        outRes: PolyhedralBoundedSolid,
    ): void {
        let laminae: PolyhedralBoundedSolid = new PolyhedralBoundedSolid();
        let i: number;
        let j: number;

        for (i = 0; i < inSolidA.getPolygonsList().size(); i++) {
            let faceA: _PolyhedralBoundedSolidFace = inSolidA.getPolygonsList().get(i)!;
            for (j = 0; j < inSolidB.getPolygonsList().size(); j++) {
                let faceB: _PolyhedralBoundedSolidFace = inSolidB.getPolygonsList().get(j)!;
                if (
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.coplanarFaces(faceA, faceB) ||
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.partialCoplanarFaceAreaOverlap(faceA, faceB)
                ) {
                    continue;
                }
                if (
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.isConvex(faceA) ||
                    !_PolyhedralBoundedSolidSetNonIntersectingClassifier.isConvex(faceB)
                ) {
                    return;
                }
                let polygon: ArrayList<Vector3Dd> =
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.coplanarFaceIntersectionPolygon(faceA, faceB);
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
            outRes.merge(laminae);
        }
    }

    /** True for a face with one loop that turns only to the left. */
    private static isConvex(face: _PolyhedralBoundedSolidFace): boolean {
        let loop: _PolyhedralBoundedSolidLoop = face.getBoundariesList().get(0)!;
        let normal: Vector3Dd = face.getContainingPlane()!.getNormal();
        let i: number;

        if (face.getBoundariesList().size() !== 1) {
            return false;
        }
        for (i = 0; i < loop.getHalfEdgesList().size(); i++) {
            let he: _PolyhedralBoundedSolidHalfEdge = loop.getHalfEdgesList().get(i)!;
            let p: Vector3Dd = he.getStartingVertex().getPosition();
            let previous: Vector3Dd = he.previous()!.getStartingVertex().getPosition();
            let next: Vector3Dd = he.next()!.getStartingVertex().getPosition();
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
    `solid`, indexed by face position. Point classification tests many
    points against the same unmutated solid, so computing each plane once
    (instead of once per point per face) removes the dominant
    Newell/tolerance-context recompute from the hot path, and the box skips
    the point-in-face test for points far from the face (Stage G). The
    returned array is only valid while `solid` is not mutated.
    */
    private static precomputeFacePlanes(solid: PolyhedralBoundedSolid | null): PolyhedralBoundedSolidFaceGeometry[] {
        if (solid === null) {
            return [];
        }
        return PolyhedralBoundedSolidFaceGeometry.of(solid);
    }

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    public static classifyPointAgainstSolid(
        solid: PolyhedralBoundedSolid | null,
        facePlanes: PolyhedralBoundedSolidFaceGeometry[],
        point: Vector3Dd,
        surfaceTolerance = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
    ): number {
        let i: number;
        let j: number;
        let face: _PolyhedralBoundedSolidFace;
        let eps = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();
        let insideVotes = 0;
        let outsideVotes = 0;

        if (solid === null || solid.getPolygonsList().size() < 1) {
            return Geometry.OUTSIDE;
        }

        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            face = solid.getPolygonsList().get(i)!;
            let facePlane: InfinitePlane = facePlanes[i]!.getPlane()!;
            if (facePlane === null) {
                continue;
            }
            if (
                Math.abs(facePlane.pointDistance(point)) <= surfaceTolerance &&
                !facePlanes[i]!.projectionExcludes(point, surfaceTolerance) &&
                face.testPointInside(point, surfaceTolerance, facePlane) !== Geometry.OUTSIDE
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

            for (i = 0; i < solid.getPolygonsList().size(); i++) {
                face = solid.getPolygonsList().get(i)!;
                let facePlane: InfinitePlane = facePlanes[i]!.getPlane()!;
                if (facePlane === null) {
                    ambiguous = true;
                    break;
                }
                let rayHit: Ray = new Ray(ray);
                let hit: Ray = facePlane.doIntersectionFirstHit(rayHit)!;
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
                let status = face.testPointInside(pi, eps, facePlane);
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
    public static interiorsOverlap(solidA: PolyhedralBoundedSolid, solidB: PolyhedralBoundedSolid): boolean {
        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB),
        );
        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.hasConfirmedInteriorOverlap(solidA, solidB);
    }

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidA` lies strictly outside `solidB`. A boundary point of A
    outside B has interior points of A around it that are outside B, so
    A \ B cannot be empty. (The converse does not hold, so a false answer
    proves nothing.)
    @internal Java package-private.
    */
    public static hasBoundaryPointOutside(solidA: PolyhedralBoundedSolid, solidB: PolyhedralBoundedSolid): boolean {
        let i: number;

        _PolyhedralBoundedSolidOperator.setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidA, solidB),
        );
        const planesB = _PolyhedralBoundedSolidSetNonIntersectingClassifier.precomputeFacePlanes(solidB);
        for (i = 0; i < solidA.getVerticesList().size(); i++) {
            if (
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                    solidB,
                    planesB,
                    solidA.getVerticesList().get(i)!.getPosition(),
                ) === Geometry.OUTSIDE
            ) {
                return true;
            }
        }
        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.someFaceWitnessIsOutside(solidA, solidB, planesB);
    }

    /**
    True when some point is strictly inside both solids. Decided from the
    boundaries by `_PolyhedralBoundedSolidInteriorOverlap`, without
    sampling.
    */
    private static hasConfirmedInteriorOverlap(
        solidA: PolyhedralBoundedSolid,
        solidB: PolyhedralBoundedSolid,
    ): boolean {
        return _PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(solidA, solidB);
    }

    private static someFaceWitnessIsOutside(
        solidA: PolyhedralBoundedSolid,
        solidB: PolyhedralBoundedSolid,
        planesB: PolyhedralBoundedSolidFaceGeometry[],
    ): boolean {
        let i: number;

        for (i = 0; i < solidA.getPolygonsList().size(); i++) {
            const witness = _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(
                solidA.getPolygonsList().get(i)!,
            );
            if (
                witness !== null &&
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
                    solidB,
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
    public static faceInteriorWitness(face: _PolyhedralBoundedSolidFace | null): Vector3Dd | null {
        let loop: _PolyhedralBoundedSolidLoop | null;
        let he: _PolyhedralBoundedSolidHalfEdge;
        let plane: InfinitePlane | null;
        const eps = _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon();

        if (face === null || face.getBoundariesList().size() < 1) {
            return null;
        }
        plane = face.getContainingPlane();
        loop = face.getBoundariesList().get(0);
        if (plane === null || loop === null || loop.getBoundaryStartHalfEdge() === null) {
            return null;
        }
        he = loop.getBoundaryStartHalfEdge()!;
        do {
            const n1 = he.next();
            if (n1 === null || n1.next() === null) {
                return null;
            }
            const c = he
                .getStartingVertex()
                .getPosition()
                .add(n1.getStartingVertex().getPosition())
                .add(n1.next()!.getStartingVertex().getPosition())
                .multiply(1.0 / 3.0);
            if (face.testPointInside(c, eps, plane) === Geometry.INSIDE) {
                return c;
            }
            he = n1;
        } while (he !== loop.getBoundaryStartHalfEdge());
        return null;
    }

    private static coplanarFaces(
        faceA: _PolyhedralBoundedSolidFace | null,
        faceB: _PolyhedralBoundedSolidFace | null,
    ): boolean {
        if (faceA === null || faceB === null) {
            return false;
        }
        const planeA = faceA.getContainingPlane();
        const planeB = faceB.getContainingPlane();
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
            faceB.getBoundariesList().size() < 1 ||
            faceB.getBoundariesList().get(0)!.getBoundaryStartHalfEdge() === null
        ) {
            return false;
        }

        return (
            Math.abs(
                planeA.pointDistance(
                    faceB.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition(),
                ),
            ) <= _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()
        );
    }

    private static partialCoplanarFaceAreaOverlap(
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
    ): boolean {
        if (
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceHasInteriorVertexOrEdgeMidpoint(faceA, faceB) ||
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceHasInteriorVertexOrEdgeMidpoint(faceB, faceA)
        ) {
            return true;
        }

        return _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceBoundariesCrossProperly(faceA, faceB);
    }

    private static coplanarFaceIntersectionPolygon(
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
    ): ArrayList<Vector3Dd> {
        const points = new ArrayList<Vector3Dd>();
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendFaceVerticesInsideOther(points, faceA, faceB);
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendFaceVerticesInsideOther(points, faceB, faceA);
        _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendBoundaryIntersections(points, faceA, faceB);
        const planeNormalA = faceA.getContainingPlane()!.getNormal();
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

    private static appendFaceVerticesInsideOther(
        points: ArrayList<Vector3Dd>,
        source: _PolyhedralBoundedSolidFace,
        target: _PolyhedralBoundedSolidFace,
    ): void {
        let i: number;

        for (i = 0; i < source.getBoundariesList().size(); i++) {
            const loop = source.getBoundariesList().get(i);
            let start: _PolyhedralBoundedSolidHalfEdge;
            let he: _PolyhedralBoundedSolidHalfEdge | null;

            if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            start = loop.getBoundaryStartHalfEdge()!;
            he = start;
            do {
                if (
                    target.testPointInside(
                        he!.getStartingVertex().getPosition(),
                        _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                    ) !== Geometry.OUTSIDE
                ) {
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendUniquePoint(
                        points,
                        he!.getStartingVertex().getPosition(),
                    );
                }
                he = he!.next();
            } while (he !== null && he !== start);
        }
    }

    private static appendBoundaryIntersections(
        points: ArrayList<Vector3Dd>,
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
    ): void {
        let i: number;
        let j: number;
        const dominantCoordinate = _PolyhedralBoundedSolidSetNonIntersectingClassifier.dominantCoordinateForFace(faceA);

        for (i = 0; i < faceA.getBoundariesList().size(); i++) {
            const loopA = faceA.getBoundariesList().get(i);
            if (loopA === null) {
                continue;
            }
            for (j = 0; j < faceB.getBoundariesList().size(); j++) {
                const loopB = faceB.getBoundariesList().get(j);
                if (loopB !== null) {
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendLoopIntersections(
                        points,
                        loopA,
                        loopB,
                        dominantCoordinate,
                    );
                }
            }
        }
    }

    private static appendLoopIntersections(
        points: ArrayList<Vector3Dd>,
        loopA: _PolyhedralBoundedSolidLoop,
        loopB: _PolyhedralBoundedSolidLoop,
        dominantCoordinate: number,
    ): void {
        let i: number;
        let j: number;

        for (i = 0; i < loopA.getHalfEdgesList().size(); i++) {
            const heA = loopA.getHalfEdgesList().get(i);
            if (heA === null || heA.next() === null) {
                continue;
            }
            for (j = 0; j < loopB.getHalfEdgesList().size(); j++) {
                const heB = loopB.getHalfEdgesList().get(j);
                if (heB === null || heB.next() === null) {
                    continue;
                }
                _PolyhedralBoundedSolidSetNonIntersectingClassifier.appendSegmentIntersection(
                    points,
                    heA,
                    heB,
                    dominantCoordinate,
                );
            }
        }
    }

    private static appendSegmentIntersection(
        points: ArrayList<Vector3Dd>,
        heA: _PolyhedralBoundedSolidHalfEdge,
        heB: _PolyhedralBoundedSolidHalfEdge,
        dominantCoordinate: number,
    ): void {
        const a1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heA.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const a2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heA.next()!.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const b1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heB.getStartingVertex().getPosition(),
            dominantCoordinate,
        );
        const b2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
            heB.next()!.getStartingVertex().getPosition(),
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
            heA
                .getStartingVertex()
                .getPosition()
                .add(
                    heA
                        .next()!
                        .getStartingVertex()
                        .getPosition()
                        .subtract(heA.getStartingVertex().getPosition())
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

    private static createLaminaFromPolygon(points: ArrayList<Vector3Dd>): PolyhedralBoundedSolid {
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

    private static faceHasInteriorVertexOrEdgeMidpoint(
        source: _PolyhedralBoundedSolidFace,
        target: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;

        for (i = 0; i < source.getBoundariesList().size(); i++) {
            const loop = source.getBoundariesList().get(i);
            let start: _PolyhedralBoundedSolidHalfEdge;
            let he: _PolyhedralBoundedSolidHalfEdge | null;

            if (loop === null || loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            start = loop.getBoundaryStartHalfEdge()!;
            he = start;
            do {
                if (
                    target.testPointInside(
                        he!.getStartingVertex().getPosition(),
                        _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                    ) === Geometry.INSIDE
                ) {
                    return true;
                }
                if (he!.next() !== null) {
                    const midpoint = he!
                        .getStartingVertex()
                        .getPosition()
                        .add(
                            he!
                                .next()!
                                .getStartingVertex()
                                .getPosition()
                                .subtract(he!.getStartingVertex().getPosition())
                                .multiply(0.5),
                        );
                    if (
                        target.testPointInside(
                            midpoint,
                            _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon(),
                        ) === Geometry.INSIDE
                    ) {
                        return true;
                    }
                }
                he = he!.next();
            } while (he !== null && he !== start);
        }

        return false;
    }

    private static faceBoundariesCrossProperly(
        faceA: _PolyhedralBoundedSolidFace,
        faceB: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;
        let j: number;
        const dominantCoordinate = _PolyhedralBoundedSolidSetNonIntersectingClassifier.dominantCoordinateForFace(faceA);

        for (i = 0; i < faceA.getBoundariesList().size(); i++) {
            const loopA = faceA.getBoundariesList().get(i);
            if (loopA === null) {
                continue;
            }
            for (j = 0; j < faceB.getBoundariesList().size(); j++) {
                const loopB = faceB.getBoundariesList().get(j);
                if (
                    loopB !== null &&
                    _PolyhedralBoundedSolidSetNonIntersectingClassifier.loopsCrossProperly(
                        loopA,
                        loopB,
                        dominantCoordinate,
                    )
                ) {
                    return true;
                }
            }
        }

        return false;
    }

    private static loopsCrossProperly(
        loopA: _PolyhedralBoundedSolidLoop,
        loopB: _PolyhedralBoundedSolidLoop,
        dominantCoordinate: number,
    ): boolean {
        let i: number;
        let j: number;

        for (i = 0; i < loopA.getHalfEdgesList().size(); i++) {
            const heA = loopA.getHalfEdgesList().get(i);
            if (heA === null || heA.next() === null) {
                continue;
            }
            const a1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                heA.getStartingVertex().getPosition(),
                dominantCoordinate,
            );
            const a2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                heA.next()!.getStartingVertex().getPosition(),
                dominantCoordinate,
            );

            for (j = 0; j < loopB.getHalfEdgesList().size(); j++) {
                const heB = loopB.getHalfEdgesList().get(j);
                if (heB === null || heB.next() === null) {
                    continue;
                }
                const b1 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                    heB.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                const b2 = _PolyhedralBoundedSolidSetNonIntersectingClassifier.projectPointTo2D(
                    heB.next()!.getStartingVertex().getPosition(),
                    dominantCoordinate,
                );
                if (_PolyhedralBoundedSolidSetNonIntersectingClassifier.segmentsCrossProperly2D(a1, a2, b1, b2)) {
                    return true;
                }
            }
        }

        return false;
    }

    private static dominantCoordinateForFace(face: _PolyhedralBoundedSolidFace): number {
        const n = face.getContainingPlane()!.getNormal();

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
