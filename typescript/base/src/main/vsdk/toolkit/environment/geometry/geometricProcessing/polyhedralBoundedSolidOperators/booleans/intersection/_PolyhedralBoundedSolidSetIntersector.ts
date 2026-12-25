//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
import { Geometry } from "../../../../Geometry.js";
import { InfinitePlane } from "../../../../surface/InfinitePlane.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidFaceGeometry } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.js";
import { _PolyhedralBoundedSolidEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import { _PolyhedralBoundedSolidSetOperatorVertexFace } from "../classification/_PolyhedralBoundedSolidSetOperatorVertexFace.js";
import { _PolyhedralBoundedSolidSetOperatorVertexVertex } from "../classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.js";

/**
Big phase 0 of the set operations: finds the points where the boundaries of
the two solids touch and makes each one a vertex, so that only vertex/vertex
and vertex/face contacts are left ([MANT1988] Sec. 15.3, Program 15.2).

<p>The book tests every edge with every face and finds the contacts with the
boundary of the face on the way. Inside the tolerance such tests can
disagree: a vertex can be on an edge, and next to it the edge of that vertex
can cross a face of that edge. Here the contacts are found from the smallest
element to the largest one, and what has a contact already is not tested
again: vertices with vertices, vertices with edges, edges with edges,
vertices with faces and edges with faces. Both solids are given the same
position at a contact.</p>
*/
export class _PolyhedralBoundedSolidSetIntersector extends _PolyhedralBoundedSolidOperator {
    public static readonly A = 0;
    public static readonly B = 1;

    /** Distance, in tolerances, under which two elements touch. */
    private static readonly REACH_IN_TOLERANCES = 2.0;

    private readonly solids: PolyhedralBoundedSolid[];
    private readonly reach: number;
    private readonly result: GenerationResult = new GenerationResult();

    /** Vertex or face of the other solid that each vertex touches. */
    private readonly vertexContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidVertex> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex
    >();
    private readonly faceContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidFace> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace
    >();

    /** Elements of each solid that are in the box of the other one. */
    private readonly vertices: ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>> = new ArrayList<
        ArrayList<_PolyhedralBoundedSolidVertex>
    >();
    private readonly edges: ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>> = new ArrayList<
        ArrayList<_PolyhedralBoundedSolidEdge>
    >();

    private constructor(a: PolyhedralBoundedSolid, b: PolyhedralBoundedSolid, reach: number) {
        super();
        this.solids = [a, b];
        this.reach = reach;
    }

    /**
    Distance under which two elements touch.
    @param factor part of the usual one
    */
    public static reach(factor: number): number {
        return (
            factor *
            _PolyhedralBoundedSolidSetIntersector.REACH_IN_TOLERANCES *
            _PolyhedralBoundedSolidOperator.numericContext.bigEpsilon()
        );
    }

    public static setOpGenerate(
        inSolidA: PolyhedralBoundedSolid,
        inSolidB: PolyhedralBoundedSolid,
        reachFactor: number,
    ): GenerationResult {
        let intersector: _PolyhedralBoundedSolidSetIntersector = new _PolyhedralBoundedSolidSetIntersector(
            inSolidA,
            inSolidB,
            _PolyhedralBoundedSolidSetIntersector.reach(reachFactor),
        );

        intersector.selectElements();
        intersector.joinVerticesWithVertices();
        intersector.joinVerticesWithEdges(_PolyhedralBoundedSolidSetIntersector.A);
        intersector.joinVerticesWithEdges(_PolyhedralBoundedSolidSetIntersector.B);
        intersector.joinEdgesWithEdges();
        intersector.joinVerticesWithFaces(_PolyhedralBoundedSolidSetIntersector.A);
        intersector.joinVerticesWithFaces(_PolyhedralBoundedSolidSetIntersector.B);
        intersector.joinEdgesWithFaces(_PolyhedralBoundedSolidSetIntersector.A);
        intersector.joinEdgesWithFaces(_PolyhedralBoundedSolidSetIntersector.B);
        return intersector.result;
    }

    //= Elements ============================================================

    private selectElements(): void {
        let boxes: Vector3Dd[][] = [
            _PolyhedralBoundedSolidSetIntersector.box(this.solids[_PolyhedralBoundedSolidSetIntersector.A]!),
            _PolyhedralBoundedSolidSetIntersector.box(this.solids[_PolyhedralBoundedSolidSetIntersector.B]!),
        ];
        let k: number;
        let i: number;

        for (k = 0; k < 2; k++) {
            let nearVertices: ArrayList<_PolyhedralBoundedSolidVertex> = new ArrayList<_PolyhedralBoundedSolidVertex>();
            let nearEdges: ArrayList<_PolyhedralBoundedSolidEdge> = new ArrayList<_PolyhedralBoundedSolidEdge>();
            let box: Vector3Dd[] = boxes[1 - k]!;

            for (i = 0; i < this.solids[k]!.getVerticesList().size(); i++) {
                let v: _PolyhedralBoundedSolidVertex = this.solids[k]!.getVerticesList().get(i)!;
                if (this.boxesTouch(v.getPosition(), v.getPosition(), box[0]!, box[1]!)) {
                    nearVertices.add(v);
                }
            }
            for (i = 0; i < this.solids[k]!.getEdgesList().size(); i++) {
                let e: _PolyhedralBoundedSolidEdge = this.solids[k]!.getEdgesList().get(i)!;
                if (
                    this.boxesTouch(
                        _PolyhedralBoundedSolidSetIntersector.start(e).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(e).getPosition(),
                        box[0]!,
                        box[1]!,
                    )
                ) {
                    nearEdges.add(e);
                }
            }
            this.vertices.add(nearVertices);
            this.edges.add(nearEdges);
        }
    }

    private static box(solid: PolyhedralBoundedSolid): Vector3Dd[] {
        let minMax = solid.getMinMax();

        return [new Vector3Dd(minMax[0]!, minMax[1]!, minMax[2]!), new Vector3Dd(minMax[3]!, minMax[4]!, minMax[5]!)];
    }

    private static start(e: _PolyhedralBoundedSolidEdge): _PolyhedralBoundedSolidVertex {
        return e.getRightHalf()!.getStartingVertex();
    }

    private static end(e: _PolyhedralBoundedSolidEdge): _PolyhedralBoundedSolidVertex {
        return e.getLeftHalf()!.getStartingVertex();
    }

    /** Each box is given by two opposite corners, in any order. */
    private boxesTouch(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd, d: Vector3Dd): boolean {
        return (
            this.intervalsTouch(a.x(), b.x(), c.x(), d.x()) &&
            this.intervalsTouch(a.y(), b.y(), c.y(), d.y()) &&
            this.intervalsTouch(a.z(), b.z(), c.z(), d.z())
        );
    }

    /** The margin covers the positions that the joins change. */
    private intervalsTouch(a: number, b: number, c: number, d: number): boolean {
        let margin = 4.0 * this.reach;

        return Math.max(a, b) + margin >= Math.min(c, d) && Math.max(c, d) + margin >= Math.min(a, b);
    }

    //= Contacts ============================================================

    private isFree(v: _PolyhedralBoundedSolidVertex): boolean {
        return !this.vertexContacts.has(v) && !this.faceContacts.has(v);
    }

    /** True when generate found the vertex in contact with the face. */
    private touches(v: _PolyhedralBoundedSolidVertex, face: _PolyhedralBoundedSolidFace): boolean {
        let other = this.vertexContacts.get(v) ?? null;

        if (other === null) {
            return (this.faceContacts.get(v) ?? null) === face;
        }
        let he: _PolyhedralBoundedSolidHalfEdge = other.getEmanatingHalfEdge()!;
        do {
            if (he.getParentLoop().getParentFace() === face) {
                return true;
            }
            he = he.mirrorHalfEdge()!.next()!;
        } while (he !== other.getEmanatingHalfEdge());
        return false;
    }

    /** Puts the vertex of `solid` at the position of the other one. */
    private join(solid: number, v: _PolyhedralBoundedSolidVertex, other: _PolyhedralBoundedSolidVertex): void {
        let contact: _PolyhedralBoundedSolidSetOperatorVertexVertex =
            new _PolyhedralBoundedSolidSetOperatorVertexVertex();

        contact.setVa(solid === _PolyhedralBoundedSolidSetIntersector.A ? v : other);
        contact.setVb(solid === _PolyhedralBoundedSolidSetIntersector.A ? other : v);
        v.setPosition(other.getPosition());
        this.vertexContacts.set(v, other);
        this.vertexContacts.set(other, v);
        this.result.sonvv().add(contact);
    }

    private joinWithFace(solid: number, v: _PolyhedralBoundedSolidVertex, face: _PolyhedralBoundedSolidFace): void {
        let contact: _PolyhedralBoundedSolidSetOperatorVertexFace = new _PolyhedralBoundedSolidSetOperatorVertexFace();

        contact.setV(v);
        contact.setF(face);
        this.faceContacts.set(v, face);
        (solid === _PolyhedralBoundedSolidSetIntersector.A ? this.result.sonva() : this.result.sonvb()).add(contact);
    }

    /** Divides the edge; the part after `position` is a new edge. */
    private divide(solid: number, e: _PolyhedralBoundedSolidEdge, position: Vector3Dd): _PolyhedralBoundedSolidVertex {
        let id =
            _PolyhedralBoundedSolidOperator.idNamespace !== null
                ? _PolyhedralBoundedSolidOperator.idNamespace.nextVertexId(this.solids[solid]!, this.solids[1 - solid]!)
                : Math.max(
                      this.solids[_PolyhedralBoundedSolidSetIntersector.A]!.getMaxVertexId(),
                      this.solids[_PolyhedralBoundedSolidSetIntersector.B]!.getMaxVertexId(),
                  ) + 1;

        PolyhedralBoundedSolidEulerOperators.lmev(
            this.solids[solid]!,
            e.getRightHalf(),
            e.getLeftHalf()!.next(),
            id,
            position,
        );
        this.edges.get(solid).add(e.getRightHalf()!.previous()!.getParentEdge()!);
        return e.getRightHalf()!.getStartingVertex();
    }

    //= Vertices ============================================================

    private joinVerticesWithVertices(): void {
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(_PolyhedralBoundedSolidSetIntersector.B).size(); i++) {
            let v: _PolyhedralBoundedSolidVertex = this.vertices.get(_PolyhedralBoundedSolidSetIntersector.B).get(i);
            let nearest: _PolyhedralBoundedSolidVertex | null = null;
            let best = this.reach;
            for (j = 0; j < this.vertices.get(_PolyhedralBoundedSolidSetIntersector.A).size(); j++) {
                let other = this.vertices.get(_PolyhedralBoundedSolidSetIntersector.A).get(j);
                if (
                    !this.boxesTouch(v.getPosition(), v.getPosition(), other.getPosition(), other.getPosition()) ||
                    !this.isFree(other)
                ) {
                    continue;
                }
                let distance = v.getPosition().subtract(other.getPosition()).length();
                if (distance <= best) {
                    best = distance;
                    nearest = other;
                }
            }
            if (nearest !== null) {
                this.join(_PolyhedralBoundedSolidSetIntersector.B, v, nearest);
            }
        }
    }

    private joinVerticesWithEdges(solid: number): void {
        let others: ArrayList<_PolyhedralBoundedSolidEdge> = this.edges.get(1 - solid);
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(solid).size(); i++) {
            let v: _PolyhedralBoundedSolidVertex = this.vertices.get(solid).get(i);
            let nearest: _PolyhedralBoundedSolidEdge | null = null;
            let best = this.reach;
            if (!this.isFree(v)) {
                continue;
            }
            for (j = 0; j < others.size(); j++) {
                let e: _PolyhedralBoundedSolidEdge = others.get(j);
                let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(e).getPosition();
                let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(e).getPosition();
                if (!this.boxesTouch(v.getPosition(), v.getPosition(), p, q)) {
                    continue;
                }
                let along: Vector3Dd = q.subtract(p);
                let t = v.getPosition().subtract(p).dotProduct(along) / along.dotProduct(along);
                if (!(t > 0.0 && t < 1.0)) {
                    continue;
                }
                let distance = p.add(along.multiply(t)).subtract(v.getPosition()).length();
                if (distance <= best) {
                    best = distance;
                    nearest = e;
                }
            }
            if (nearest !== null) {
                this.join(solid, v, this.divide(1 - solid, nearest, v.getPosition()));
            }
        }
    }

    private joinVerticesWithFaces(solid: number): void {
        let other: PolyhedralBoundedSolid = this.solids[1 - solid]!;
        let faces: PolyhedralBoundedSolidFaceGeometry[] = PolyhedralBoundedSolidFaceGeometry.of(other);
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(solid).size(); i++) {
            let v: _PolyhedralBoundedSolidVertex = this.vertices.get(solid).get(i);
            let nearest = -1;
            let best = this.reach;
            if (!this.isFree(v)) {
                continue;
            }
            for (j = 0; j < faces.length; j++) {
                let plane: InfinitePlane = faces[j]!.getPlane()!;
                if (
                    plane === null ||
                    Math.abs(plane.pointDistance(v.getPosition())) > best ||
                    !this.isInside(other.getPolygonsList().get(j)!, faces[j]!, plane.projectPoint(v.getPosition()))
                ) {
                    continue;
                }
                best = Math.abs(plane.pointDistance(v.getPosition()));
                nearest = j;
            }
            if (nearest >= 0) {
                v.setPosition(faces[nearest]!.getPlane()!.projectPoint(v.getPosition()));
                this.joinWithFace(solid, v, other.getPolygonsList().get(nearest)!);
            }
        }
    }

    private isInside(
        face: _PolyhedralBoundedSolidFace,
        geometry: PolyhedralBoundedSolidFaceGeometry,
        point: Vector3Dd,
    ): boolean {
        return (
            !geometry.projectionExcludes(point, _PolyhedralBoundedSolidOperator.numericContext.epsilon()) &&
            face.testPointInside(
                point,
                _PolyhedralBoundedSolidOperator.numericContext.epsilon(),
                geometry.getPlane(),
            ) !== Geometry.OUTSIDE
        );
    }

    //= Edges ===============================================================

    private joinEdgesWithEdges(): void {
        let i: number;
        let j: number;

        for (i = 0; i < this.edges.get(_PolyhedralBoundedSolidSetIntersector.A).size(); i++) {
            for (j = 0; j < this.edges.get(_PolyhedralBoundedSolidSetIntersector.B).size(); j++) {
                let a: _PolyhedralBoundedSolidEdge = this.edges.get(_PolyhedralBoundedSolidSetIntersector.A).get(i);
                let b: _PolyhedralBoundedSolidEdge = this.edges.get(_PolyhedralBoundedSolidSetIntersector.B).get(j);
                if (
                    this.boxesTouch(
                        _PolyhedralBoundedSolidSetIntersector.start(a).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(a).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.start(b).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(b).getPosition(),
                    )
                ) {
                    this.joinEdges(a, b);
                }
            }
        }
    }

    private joinEdges(a: _PolyhedralBoundedSolidEdge, b: _PolyhedralBoundedSolidEdge): void {
        if (this.shareContact(a, b)) {
            return;
        }
        let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(a).getPosition();
        let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(b).getPosition();
        let alongA: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(a).getPosition().subtract(p);
        let alongB: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(b).getPosition().subtract(q);
        let normal: Vector3Dd = alongA.crossProduct(alongB);
        let area = normal.dotProduct(normal);

        if (area <= 0.0) {
            return;
        }
        let between: Vector3Dd = q.subtract(p);
        let s = between.crossProduct(alongB).dotProduct(normal) / area;
        let t = between.crossProduct(alongA).dotProduct(normal) / area;
        if (
            !(s > 0.0 && s < 1.0 && t > 0.0 && t < 1.0) ||
            Math.abs(between.dotProduct(normal)) > this.reach * Math.sqrt(area)
        ) {
            return;
        }
        let position: Vector3Dd = p
            .add(alongA.multiply(s))
            .add(q.add(alongB.multiply(t)))
            .multiply(0.5);
        this.join(
            _PolyhedralBoundedSolidSetIntersector.A,
            this.divide(_PolyhedralBoundedSolidSetIntersector.A, a, position),
            this.divide(_PolyhedralBoundedSolidSetIntersector.B, b, position),
        );
    }

    private shareContact(a: _PolyhedralBoundedSolidEdge, b: _PolyhedralBoundedSolidEdge): boolean {
        let first = this.vertexContacts.get(_PolyhedralBoundedSolidSetIntersector.start(a)) ?? null;
        let second = this.vertexContacts.get(_PolyhedralBoundedSolidSetIntersector.end(a)) ?? null;

        return (
            (first !== null &&
                (first === _PolyhedralBoundedSolidSetIntersector.start(b) ||
                    first === _PolyhedralBoundedSolidSetIntersector.end(b))) ||
            (second !== null &&
                (second === _PolyhedralBoundedSolidSetIntersector.start(b) ||
                    second === _PolyhedralBoundedSolidSetIntersector.end(b)))
        );
    }

    private joinEdgesWithFaces(solid: number): void {
        let other: PolyhedralBoundedSolid = this.solids[1 - solid]!;
        let faces: PolyhedralBoundedSolidFaceGeometry[] = PolyhedralBoundedSolidFaceGeometry.of(other);
        let i: number;
        let j: number;

        for (i = 0; i < this.edges.get(solid).size(); i++) {
            let e: _PolyhedralBoundedSolidEdge = this.edges.get(solid).get(i);
            for (j = 0; j < faces.length; j++) {
                if (
                    faces[j]!.getPlane() !== null &&
                    !faces[j]!.segmentSeparatedFrom(
                        _PolyhedralBoundedSolidSetIntersector.start(e).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(e).getPosition(),
                        this.reach,
                    )
                ) {
                    this.joinEdgeWithFace(solid, e, other.getPolygonsList().get(j)!, faces[j]!);
                }
            }
        }
    }

    private joinEdgeWithFace(
        solid: number,
        e: _PolyhedralBoundedSolidEdge,
        face: _PolyhedralBoundedSolidFace,
        geometry: PolyhedralBoundedSolidFaceGeometry,
    ): void {
        let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(e).getPosition();
        let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(e).getPosition();
        let before = geometry.getPlane()!.pointDistance(p);
        let after = geometry.getPlane()!.pointDistance(q);

        if (
            !((before < 0.0 && after > 0.0) || (before > 0.0 && after < 0.0)) ||
            this.touches(_PolyhedralBoundedSolidSetIntersector.start(e), face) ||
            this.touches(_PolyhedralBoundedSolidSetIntersector.end(e), face)
        ) {
            return;
        }
        let position: Vector3Dd = p.add(q.subtract(p).multiply(before / (before - after)));
        if (this.isInside(face, geometry, position)) {
            this.joinWithFace(solid, this.divide(solid, e, position), face);
        }
    }
}

/** Lists of contacts, as in program [MANT1988].15.1. */
export class GenerationResult {
    private readonly sonvvValue: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> =
        new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex>();
    private readonly sonvaValue: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> =
        new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>();
    private readonly sonvbValue: ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> =
        new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>();

    public sonvv(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> {
        return this.sonvvValue;
    }

    public sonva(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> {
        return this.sonvaValue;
    }

    public sonvb(): ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> {
        return this.sonvbValue;
    }
}

type _GenerationResult = GenerationResult;

export namespace _PolyhedralBoundedSolidSetIntersector {
    export type GenerationResult = _GenerationResult;
}
