//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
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

    /// BORROW: operand solid of the caller, edited in place
    private readonly solidsRef: PolyhedralBoundedSolid[];
    private readonly reach: number;
    private readonly result: GenerationResult = new GenerationResult();

    /** Vertex or face of the other solid that each vertex touches. */
    /// ARENA: vertices of an operand solid; released with that solid
    private readonly vertexContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidVertex> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex
    >();
    /// ARENA: faces of an operand solid; released with that solid
    private readonly faceContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidFace> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace
    >();

    /** Elements of each solid that are in the box of the other one. */
    /// ARENA: vertices of an operand solid; released with that solid
    private readonly vertices: ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>> = new ArrayList<
        ArrayList<_PolyhedralBoundedSolidVertex>
    >();
    /// ARENA: edges of an operand solid; released with that solid
    private readonly edges: ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>> = new ArrayList<
        ArrayList<_PolyhedralBoundedSolidEdge>
    >();

    /// BORROW: `aRef`, `bRef`: operand solid of the caller, edited in place
    private constructor(aRef: PolyhedralBoundedSolid, bRef: PolyhedralBoundedSolid, reach: number) {
        super();
        this.solidsRef = [aRef, bRef];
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

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand solid of the caller, edited in place
    public static setOpGenerate(
        inSolidARef: PolyhedralBoundedSolid,
        inSolidBRef: PolyhedralBoundedSolid,
        reachFactor: number,
    ): GenerationResult {
        let intersector: _PolyhedralBoundedSolidSetIntersector = new _PolyhedralBoundedSolidSetIntersector(
            inSolidARef,
            inSolidBRef,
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
            _PolyhedralBoundedSolidSetIntersector.box(this.solidsRef[_PolyhedralBoundedSolidSetIntersector.A]!),
            _PolyhedralBoundedSolidSetIntersector.box(this.solidsRef[_PolyhedralBoundedSolidSetIntersector.B]!),
        ];
        let k: number;
        let i: number;

        for (k = 0; k < 2; k++) {
            let nearVertices: ArrayList<_PolyhedralBoundedSolidVertex> = new ArrayList<_PolyhedralBoundedSolidVertex>();
            let nearEdges: ArrayList<_PolyhedralBoundedSolidEdge> = new ArrayList<_PolyhedralBoundedSolidEdge>();
            /// BORROW: element of `boxes`; valid in this function
            let boxRef: Vector3Dd[] = boxes[1 - k]!;

            for (i = 0; i < this.solidsRef[k]!.getVerticesList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let vRef: _PolyhedralBoundedSolidVertex = this.solidsRef[k]!.getVerticesList().get(i)!;
                if (this.boxesTouch(vRef.getPosition(), vRef.getPosition(), boxRef[0]!, boxRef[1]!)) {
                    nearVertices.add(vRef);
                }
            }
            for (i = 0; i < this.solidsRef[k]!.getEdgesList().size(); i++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let eRef: _PolyhedralBoundedSolidEdge = this.solidsRef[k]!.getEdgesList().get(i)!;
                if (
                    this.boxesTouch(
                        _PolyhedralBoundedSolidSetIntersector.start(eRef).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(eRef).getPosition(),
                        boxRef[0]!,
                        boxRef[1]!,
                    )
                ) {
                    nearEdges.add(eRef);
                }
            }
            this.vertices.add(nearVertices);
            this.edges.add(nearEdges);
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private static box(solidRef: PolyhedralBoundedSolid): Vector3Dd[] {
        /// OWN: released at the end of this function
        let minMax = solidRef.getMinMax();

        return [new Vector3Dd(minMax[0]!, minMax[1]!, minMax[2]!), new Vector3Dd(minMax[3]!, minMax[4]!, minMax[5]!)];
    }

    /// BORROW: `eRef`: valid during the call
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    private static start(eRef: _PolyhedralBoundedSolidEdge): _PolyhedralBoundedSolidVertex {
        return eRef.getRightHalf()!.getStartingVertex();
    }

    /// BORROW: `eRef`: valid during the call
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    private static end(eRef: _PolyhedralBoundedSolidEdge): _PolyhedralBoundedSolidVertex {
        return eRef.getLeftHalf()!.getStartingVertex();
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

    /// BORROW: `vRef`: valid during the call
    private isFree(vRef: _PolyhedralBoundedSolidVertex): boolean {
        return !this.vertexContacts.has(vRef) && !this.faceContacts.has(vRef);
    }

    /** True when generate found the vertex in contact with the face. */
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid
    /// BORROW: `faceRef`: valid during the call
    private touches(vRef: _PolyhedralBoundedSolidVertex, faceRef: _PolyhedralBoundedSolidFace): boolean {
        /// BORROW: element of `vertexContacts`; valid in this function
        let otherRef = this.vertexContacts.get(vRef) ?? null;

        if (otherRef === null) {
            return (this.faceContacts.get(vRef) ?? null) === faceRef;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = otherRef.getEmanatingHalfEdge()!;
        do {
            if (heRef.getParentLoop().getParentFace() === faceRef) {
                return true;
            }
            heRef = heRef.mirrorHalfEdge()!.next()!;
        } while (heRef !== otherRef.getEmanatingHalfEdge());
        return false;
    }

    /** Puts the vertex of `solid` at the position of the other one. */
    /// ARENA: `vRef`, `otherRef`: vertex of the solid's `verticesList`; released with the solid
    private join(solid: number, vRef: _PolyhedralBoundedSolidVertex, otherRef: _PolyhedralBoundedSolidVertex): void {
        let contact: _PolyhedralBoundedSolidSetOperatorVertexVertex =
            new _PolyhedralBoundedSolidSetOperatorVertexVertex();

        contact.setVa(solid === _PolyhedralBoundedSolidSetIntersector.A ? vRef : otherRef);
        contact.setVb(solid === _PolyhedralBoundedSolidSetIntersector.A ? otherRef : vRef);
        vRef.setPosition(otherRef.getPosition());
        this.vertexContacts.set(vRef, otherRef);
        this.vertexContacts.set(otherRef, vRef);
        this.result.sonvv().add(contact);
    }

    /// ARENA: `vRef`: vertex of an operand solid, kept in `faceContacts`; released with that solid
    /// ARENA: `faceRef`: face of an operand solid, kept in `faceContacts`; released with that solid
    private joinWithFace(
        solid: number,
        vRef: _PolyhedralBoundedSolidVertex,
        faceRef: _PolyhedralBoundedSolidFace,
    ): void {
        let contact: _PolyhedralBoundedSolidSetOperatorVertexFace = new _PolyhedralBoundedSolidSetOperatorVertexFace();

        contact.setV(vRef);
        contact.setF(faceRef);
        this.faceContacts.set(vRef, faceRef);
        (solid === _PolyhedralBoundedSolidSetIntersector.A ? this.result.sonva() : this.result.sonvb()).add(contact);
    }

    /** Divides the edge; the part after `position` is a new edge. */
    /// BORROW: `eRef`: valid during the call
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    private divide(
        solid: number,
        eRef: _PolyhedralBoundedSolidEdge,
        position: Vector3Dd,
    ): _PolyhedralBoundedSolidVertex {
        let id =
            _PolyhedralBoundedSolidOperator.idNamespaceRef !== null
                ? _PolyhedralBoundedSolidOperator.idNamespaceRef.nextVertexId(
                      this.solidsRef[solid]!,
                      this.solidsRef[1 - solid]!,
                  )
                : Math.max(
                      this.solidsRef[_PolyhedralBoundedSolidSetIntersector.A]!.getMaxVertexId(),
                      this.solidsRef[_PolyhedralBoundedSolidSetIntersector.B]!.getMaxVertexId(),
                  ) + 1;

        PolyhedralBoundedSolidEulerOperators.lmev(
            this.solidsRef[solid]!,
            eRef.getRightHalf(),
            eRef.getLeftHalf()!.next(),
            id,
            position,
        );
        this.edges.get(solid).add(eRef.getRightHalf()!.previous()!.getParentEdge()!);
        return eRef.getRightHalf()!.getStartingVertex();
    }

    //= Vertices ============================================================

    private joinVerticesWithVertices(): void {
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(_PolyhedralBoundedSolidSetIntersector.B).size(); i++) {
            /// BORROW: element of `vertices.get(_PolyhedralBoundedSolidSetIntersector.B)`; valid in this function
            let vRef: _PolyhedralBoundedSolidVertex = this.vertices.get(_PolyhedralBoundedSolidSetIntersector.B).get(i);
            /// BORROW: `otherRef`; valid in this function
            let nearestRef: _PolyhedralBoundedSolidVertex | null = null;
            let best = this.reach;
            for (j = 0; j < this.vertices.get(_PolyhedralBoundedSolidSetIntersector.A).size(); j++) {
                /// BORROW: element of `vertices.get(_PolyhedralBoundedSolidSetIntersector.A)`; valid in this function
                let otherRef = this.vertices.get(_PolyhedralBoundedSolidSetIntersector.A).get(j);
                if (
                    !this.boxesTouch(
                        vRef.getPosition(),
                        vRef.getPosition(),
                        otherRef.getPosition(),
                        otherRef.getPosition(),
                    ) ||
                    !this.isFree(otherRef)
                ) {
                    continue;
                }
                let distance = vRef.getPosition().subtract(otherRef.getPosition()).length();
                if (distance <= best) {
                    best = distance;
                    nearestRef = otherRef;
                }
            }
            if (nearestRef !== null) {
                this.join(_PolyhedralBoundedSolidSetIntersector.B, vRef, nearestRef);
            }
        }
    }

    private joinVerticesWithEdges(solid: number): void {
        let others: ArrayList<_PolyhedralBoundedSolidEdge> = this.edges.get(1 - solid);
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(solid).size(); i++) {
            /// BORROW: element of `vertices.get(solid)`; valid in this function
            let vRef: _PolyhedralBoundedSolidVertex = this.vertices.get(solid).get(i);
            /// BORROW: `eRef`; valid in this function
            let nearestRef: _PolyhedralBoundedSolidEdge | null = null;
            let best = this.reach;
            if (!this.isFree(vRef)) {
                continue;
            }
            for (j = 0; j < others.size(); j++) {
                /// BORROW: element of `others`; valid in this function
                let eRef: _PolyhedralBoundedSolidEdge = others.get(j);
                let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(eRef).getPosition();
                let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(eRef).getPosition();
                if (!this.boxesTouch(vRef.getPosition(), vRef.getPosition(), p, q)) {
                    continue;
                }
                let along: Vector3Dd = q.subtract(p);
                let t = vRef.getPosition().subtract(p).dotProduct(along) / along.dotProduct(along);
                if (!(t > 0.0 && t < 1.0)) {
                    continue;
                }
                let distance = p.add(along.multiply(t)).subtract(vRef.getPosition()).length();
                if (distance <= best) {
                    best = distance;
                    nearestRef = eRef;
                }
            }
            if (nearestRef !== null) {
                this.join(solid, vRef, this.divide(1 - solid, nearestRef, vRef.getPosition()));
            }
        }
    }

    private joinVerticesWithFaces(solid: number): void {
        /// BORROW: element of `solidsRef`; valid in this function
        let otherRef: PolyhedralBoundedSolid = this.solidsRef[1 - solid]!;
        let faces: PolyhedralBoundedSolidFaceGeometry[] = PolyhedralBoundedSolidFaceGeometry.of(otherRef);
        let i: number;
        let j: number;

        for (i = 0; i < this.vertices.get(solid).size(); i++) {
            /// BORROW: element of `vertices.get(solid)`; valid in this function
            let vRef: _PolyhedralBoundedSolidVertex = this.vertices.get(solid).get(i);
            let nearest = -1;
            let best = this.reach;
            if (!this.isFree(vRef)) {
                continue;
            }
            for (j = 0; j < faces.length; j++) {
                /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this function
                let planeRef: InfinitePlane = faces[j]!.getPlane()!;
                if (
                    planeRef === null ||
                    Math.abs(planeRef.pointDistance(vRef.getPosition())) > best ||
                    !this.isInside(
                        otherRef.getPolygonsList().get(j)!,
                        faces[j]!,
                        planeRef.projectPoint(vRef.getPosition()),
                    )
                ) {
                    continue;
                }
                best = Math.abs(planeRef.pointDistance(vRef.getPosition()));
                nearest = j;
            }
            if (nearest >= 0) {
                vRef.setPosition(faces[nearest]!.getPlane()!.projectPoint(vRef.getPosition()));
                this.joinWithFace(solid, vRef, otherRef.getPolygonsList().get(nearest)!);
            }
        }
    }

    /// BORROW: `faceRef`, `geometryRef`: valid during the call
    private isInside(
        faceRef: _PolyhedralBoundedSolidFace,
        geometryRef: PolyhedralBoundedSolidFaceGeometry,
        point: Vector3Dd,
    ): boolean {
        return (
            !geometryRef.projectionExcludes(point, _PolyhedralBoundedSolidOperator.numericContext.epsilon()) &&
            faceRef.testPointInside(
                point,
                _PolyhedralBoundedSolidOperator.numericContext.epsilon(),
                geometryRef.getPlane(),
            ) !== Geometry.OUTSIDE
        );
    }

    //= Edges ===============================================================

    private joinEdgesWithEdges(): void {
        let i: number;
        let j: number;

        for (i = 0; i < this.edges.get(_PolyhedralBoundedSolidSetIntersector.A).size(); i++) {
            for (j = 0; j < this.edges.get(_PolyhedralBoundedSolidSetIntersector.B).size(); j++) {
                /// BORROW: element of `edges.get(_PolyhedralBoundedSolidSetIntersector.A)`; valid in this function
                let aRef: _PolyhedralBoundedSolidEdge = this.edges.get(_PolyhedralBoundedSolidSetIntersector.A).get(i);
                /// BORROW: element of `edges.get(_PolyhedralBoundedSolidSetIntersector.B)`; valid in this function
                let bRef: _PolyhedralBoundedSolidEdge = this.edges.get(_PolyhedralBoundedSolidSetIntersector.B).get(j);
                if (
                    this.boxesTouch(
                        _PolyhedralBoundedSolidSetIntersector.start(aRef).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(aRef).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.start(bRef).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(bRef).getPosition(),
                    )
                ) {
                    this.joinEdges(aRef, bRef);
                }
            }
        }
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private joinEdges(aRef: _PolyhedralBoundedSolidEdge, bRef: _PolyhedralBoundedSolidEdge): void {
        if (this.shareContact(aRef, bRef)) {
            return;
        }
        let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(aRef).getPosition();
        let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(bRef).getPosition();
        let alongA: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(aRef).getPosition().subtract(p);
        let alongB: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(bRef).getPosition().subtract(q);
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
            this.divide(_PolyhedralBoundedSolidSetIntersector.A, aRef, position),
            this.divide(_PolyhedralBoundedSolidSetIntersector.B, bRef, position),
        );
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private shareContact(aRef: _PolyhedralBoundedSolidEdge, bRef: _PolyhedralBoundedSolidEdge): boolean {
        /// BORROW: element of `vertexContacts`; valid in this function
        let firstRef = this.vertexContacts.get(_PolyhedralBoundedSolidSetIntersector.start(aRef)) ?? null;
        /// BORROW: element of `vertexContacts`; valid in this function
        let secondRef = this.vertexContacts.get(_PolyhedralBoundedSolidSetIntersector.end(aRef)) ?? null;

        return (
            (firstRef !== null &&
                (firstRef === _PolyhedralBoundedSolidSetIntersector.start(bRef) ||
                    firstRef === _PolyhedralBoundedSolidSetIntersector.end(bRef))) ||
            (secondRef !== null &&
                (secondRef === _PolyhedralBoundedSolidSetIntersector.start(bRef) ||
                    secondRef === _PolyhedralBoundedSolidSetIntersector.end(bRef)))
        );
    }

    private joinEdgesWithFaces(solid: number): void {
        /// BORROW: element of `solidsRef`; valid in this function
        let otherRef: PolyhedralBoundedSolid = this.solidsRef[1 - solid]!;
        let faces: PolyhedralBoundedSolidFaceGeometry[] = PolyhedralBoundedSolidFaceGeometry.of(otherRef);
        let i: number;
        let j: number;

        for (i = 0; i < this.edges.get(solid).size(); i++) {
            /// BORROW: element of `edges.get(solid)`; valid in this function
            let eRef: _PolyhedralBoundedSolidEdge = this.edges.get(solid).get(i);
            for (j = 0; j < faces.length; j++) {
                if (
                    faces[j]!.getPlane() !== null &&
                    !faces[j]!.segmentSeparatedFrom(
                        _PolyhedralBoundedSolidSetIntersector.start(eRef).getPosition(),
                        _PolyhedralBoundedSolidSetIntersector.end(eRef).getPosition(),
                        this.reach,
                    )
                ) {
                    this.joinEdgeWithFace(solid, eRef, otherRef.getPolygonsList().get(j)!, faces[j]!);
                }
            }
        }
    }

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid
    /// BORROW: `eRef`, `geometryRef`: valid during the call
    private joinEdgeWithFace(
        solid: number,
        eRef: _PolyhedralBoundedSolidEdge,
        faceRef: _PolyhedralBoundedSolidFace,
        geometryRef: PolyhedralBoundedSolidFaceGeometry,
    ): void {
        let p: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.start(eRef).getPosition();
        let q: Vector3Dd = _PolyhedralBoundedSolidSetIntersector.end(eRef).getPosition();
        let before = geometryRef.getPlane()!.pointDistance(p);
        let after = geometryRef.getPlane()!.pointDistance(q);

        if (
            !((before < 0.0 && after > 0.0) || (before > 0.0 && after < 0.0)) ||
            this.touches(_PolyhedralBoundedSolidSetIntersector.start(eRef), faceRef) ||
            this.touches(_PolyhedralBoundedSolidSetIntersector.end(eRef), faceRef)
        ) {
            return;
        }
        let position: Vector3Dd = p.add(q.subtract(p).multiply(before / (before - after)));
        if (this.isInside(faceRef, geometryRef, position)) {
            this.joinWithFace(solid, this.divide(solid, eRef, position), faceRef);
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
