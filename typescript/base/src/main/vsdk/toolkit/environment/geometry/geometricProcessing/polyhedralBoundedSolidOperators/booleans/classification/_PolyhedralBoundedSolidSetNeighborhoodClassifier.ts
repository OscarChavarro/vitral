//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../../../java/lang/Double.js";
import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../common/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "../../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { _PolyhedralBoundedSolidFace } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidVertex } from "../../../../volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { NonManifoldBooleanResultException } from "../../NonManifoldBooleanResultException.js";
import { SolidOperationFailedException } from "../../SolidOperationFailedException.js";
import { _PolyhedralBoundedSolidOperator } from "../../_PolyhedralBoundedSolidOperator.js";
import { _PolyhedralBoundedSolidIdNamespace } from "../../fallbacks/_PolyhedralBoundedSolidIdNamespace.js";
import { _SetOperationContext } from "../_SetOperationContext.js";
import { _PolyhedralBoundedSolidSetIntersector } from "../intersection/_PolyhedralBoundedSolidSetIntersector.js";
import { _PolyhedralBoundedSolidSetOperatorVertexFace } from "./_PolyhedralBoundedSolidSetOperatorVertexFace.js";
import { _PolyhedralBoundedSolidSetOperatorVertexVertex } from "./_PolyhedralBoundedSolidSetOperatorVertexVertex.js";
import { _SetOperationCurveRay } from "./_SetOperationCurveRay.js";
import { _SetOperationNeighborhood } from "./_SetOperationNeighborhood.js";

/**
Classifiers of the set operations (big phases 1 and 2, [MANT1988] Sec. 15.5
and 15.6): finds how the intersection curve passes through every contact
point of the two solids and inserts the null edges that separate, on each
solid, the part of its neighborhood inside the other solid from the part
outside.

<p>Every contact is treated in the same way, as two neighborhoods with a
common centre: that of a vertex, or that of a point inside a face.</p>

<ol>
<li>The directions in which the two surfaces meet are collected: an edge
along an edge, an edge in a sector, or the line of two sectors that
cross.</li>
<li>For each of them the solids are looked at in the section perpendicular
to the direction. There the surface of each solid is two half-planes, and
each half-plane is inside the other solid, outside, or on its surface with
the same or the opposite orientation. The last two are counted as inside or
outside by {@link #countsAsInside}, the rule of [MANT1988] Sec. 15.6.2.
The curve runs along the direction when the two half-planes of a solid
differ. The answer depends on the faces around the direction only, so the
two ends of a segment of the curve agree, and both solids do.</li>
<li>The rays of the curve are taken in pairs, and each pair gives a null
edge on each solid. A pair is always next to each other around both
neighborhoods, so the null edges can be nested without crossing.</li>
</ol>

<p>The book gives the same rules as tables of cases for sectors and edges
(Programs 15.8 to 15.11), which reclassify an edge on the surface of the
other solid from the sector in which they find it. An edge shared by the
two solids could then go with one side at one of its ends and with the
other side at the other end, and the curve did not close.</p>
*/
export class _PolyhedralBoundedSolidSetNeighborhoodClassifier extends _PolyhedralBoundedSolidOperator {
    private static readonly A = _SetOperationCurveRay.A;
    private static readonly B = _SetOperationCurveRay.B;

    private static readonly OUT = 0;
    private static readonly IN = 1;
    private static readonly ON_SAME = 2;
    private static readonly ON_OPPOSITE = 3;

    /** Sine under which two planes are told apart by their contacts. */
    private static readonly NEARLY_PARALLEL = 0.1;

    /** Difference with a half turn under which a sector is straight. */
    private static readonly STRAIGHT = 1.0e-3;

    private readonly operation: number;
    private readonly solids: PolyhedralBoundedSolid[];
    private readonly ctx: _SetOperationContext;
    private readonly faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd> = new Map<
        _PolyhedralBoundedSolidFace,
        Vector3Dd
    >();

    /** Vertex or face of the other solid that each vertex touches. */
    private readonly vertexContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidVertex> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex
    >();
    private readonly faceContacts: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidFace> = new Map<
        _PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace
    >();

    private readonly contactOf: Map<_PolyhedralBoundedSolidVertex | null, _Contact> = new Map<
        _PolyhedralBoundedSolidVertex | null,
        _Contact
    >();

    private constructor(
        op: number,
        solidA: PolyhedralBoundedSolid,
        solidB: PolyhedralBoundedSolid,
        ctx: _SetOperationContext,
    ) {
        super();
        this.operation = op;
        this.solids = [solidA, solidB];
        this.ctx = ctx;
    }

    /**
    Classifies the contacts found by generate and fills `ctx.sonea`,
    `ctx.soneb` (the null edges, in pairs), `ctx.rays` and
    `ctx.insideByVertex`.
    @throws NonManifoldBooleanResultException when the parts of the two
            solids that belong to the result touch at a contact without
            being joined there by the intersection curve
    */
    public static classify(
        op: number,
        solidA: PolyhedralBoundedSolid,
        solidB: PolyhedralBoundedSolid,
        ctx: _SetOperationContext,
    ): void {
        let classifier: _PolyhedralBoundedSolidSetNeighborhoodClassifier =
            new _PolyhedralBoundedSolidSetNeighborhoodClassifier(op, solidA, solidB, ctx);
        let contacts: ArrayList<_Contact> = classifier.contacts();
        let i: number;

        // Every contact is classified before the first null edge goes in:
        // null edges change what the half-edges around a vertex reach.
        for (i = 0; i < contacts.size(); i++) {
            classifier.findRays(contacts.get(i));
        }
        for (i = 0; i < contacts.size(); i++) {
            classifier.insertNullEdges(contacts.get(i));
        }
    }

    private contacts(): ArrayList<_Contact> {
        let contacts: ArrayList<_Contact> = new ArrayList<_Contact>();
        let i: number;

        for (i = 0; i < this.ctx.sonvv!.size(); i++) {
            let found: _PolyhedralBoundedSolidSetOperatorVertexVertex = this.ctx.sonvv!.get(i);
            if (!this.isFree(found.va!) || !this.isFree(found.vb!)) {
                continue;
            }
            this.vertexContacts.set(found.va!, found.vb!);
            this.vertexContacts.set(found.vb!, found.va!);
            let contact: _Contact = new _Contact();
            contact.vertex[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = found.va;
            contact.vertex[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = found.vb;
            contacts.add(contact);
        }
        for (i = 0; i < this.ctx.sonva!.size(); i++) {
            this.addVertexOnFace(this.ctx.sonva!.get(i), _PolyhedralBoundedSolidSetNeighborhoodClassifier.A, contacts);
        }
        for (i = 0; i < this.ctx.sonvb!.size(); i++) {
            this.addVertexOnFace(this.ctx.sonvb!.get(i), _PolyhedralBoundedSolidSetNeighborhoodClassifier.B, contacts);
        }
        for (i = 0; i < contacts.size(); i++) {
            let contact: _Contact = contacts.get(i);
            contact.buildNeighborhoods(this.faceNormals);
            this.contactOf.set(contact.vertex[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!, contact);
            this.contactOf.set(contact.vertex[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!, contact);
        }
        this.contactOf.delete(null);
        for (i = 0; i < contacts.size(); i++) {
            this.findCoplanarFaces(contacts.get(i));
        }
        return contacts;
    }

    /**
    A vertex touches the other solid at one element. Inside the tolerance
    band generate can report a second one, next to the first.
    */
    private isFree(v: _PolyhedralBoundedSolidVertex): boolean {
        return !this.vertexContacts.has(v) && !this.faceContacts.has(v);
    }

    private addVertexOnFace(
        found: _PolyhedralBoundedSolidSetOperatorVertexFace,
        solidOfVertex: number,
        contacts: ArrayList<_Contact>,
    ): void {
        if (!this.isFree(found.v!)) {
            return;
        }
        this.faceContacts.set(found.v!, found.f!);
        let contact: _Contact = new _Contact();
        contact.vertex[solidOfVertex] = found.v;
        contact.face = found.f;
        contacts.add(contact);
    }

    /** True when generate found the vertex in contact with the face. */
    private touches(v: _PolyhedralBoundedSolidVertex, face: _PolyhedralBoundedSolidFace): boolean {
        let other = this.vertexContacts.get(v) ?? null;

        if (other === null) {
            return (this.faceContacts.get(v) ?? null) === face;
        }
        let he: _PolyhedralBoundedSolidHalfEdge = other.emanatingHalfEdge!;
        do {
            if (he.parentLoop.parentFace === face) {
                return true;
            }
            he = he.mirrorHalfEdge()!.next()!;
        } while (he !== other.emanatingHalfEdge);
        return false;
    }

    //= Relative position of two sectors ===================================

    /**
    Finds the pairs of faces that lie on one plane where they overlap around
    a contact. The overlap is a polygon, and the two faces are on one plane
    there when all its corners are contacts. Away from it the faces can be
    apart, when there is a small angle between them.
    */
    private findCoplanarFaces(contact: _Contact): void {
        let a: _SetOperationNeighborhood = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;
        let b: _SetOperationNeighborhood = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!;
        let i: number;
        let j: number;
        let k: number;

        for (i = 0; i < a.numberOfSectors(); i++) {
            for (j = 0; j < b.numberOfSectors(); j++) {
                let faceOfA: _PolyhedralBoundedSolidFace = a.faceOfSector(i);
                let faceOfB: _PolyhedralBoundedSolidFace = b.faceOfSector(j);
                let sine = a.normals.get(i).crossProduct(b.normals.get(j)).length();
                if (
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contact, faceOfA, faceOfB) ||
                    sine >= _PolyhedralBoundedSolidSetNeighborhoodClassifier.NEARLY_PARALLEL
                ) {
                    continue;
                }
                if (
                    sine <=
                    this.ctx.reachFactor * _PolyhedralBoundedSolidOperator.numericContext.unitVectorTolerance()
                ) {
                    contact.addCoplanarFaces(faceOfA, faceOfB);
                } else if (this.haveDifferentDirections(this.sharedSpokes(contact, faceOfA, faceOfB))) {
                    let corners: ArrayList<_Contact> = this.cornersOfOverlap(contact, faceOfA, faceOfB)!;
                    for (k = 0; corners !== null && k < corners.size(); k++) {
                        corners.get(k).addCoplanarFaces(faceOfA, faceOfB);
                    }
                }
            }
        }
    }

    /**
    Contacts around the overlap of two faces, from one of them. A contact
    that is not followed by others in two directions means that the overlap
    has a corner where the faces are apart.
    @return null in that case
    */
    private cornersOfOverlap(
        first: _Contact,
        faceOfA: _PolyhedralBoundedSolidFace,
        faceOfB: _PolyhedralBoundedSolidFace,
    ): ArrayList<_Contact> | null {
        let corners: ArrayList<_Contact> = new ArrayList<_Contact>();
        let i: number;
        let j: number;

        corners.add(first);
        for (i = 0; i < corners.size(); i++) {
            let shared: ArrayList<_PolyhedralBoundedSolidHalfEdge> = this.sharedSpokes(
                corners.get(i),
                faceOfA,
                faceOfB,
            );
            let neighbor: _Contact | null = null;
            let hasTwo = false;
            for (j = 0; j < shared.size(); j++) {
                let next = this.contactOf.get(shared.get(j).next()!.startingVertex) ?? null;
                hasTwo = hasTwo || (neighbor !== null && next !== neighbor);
                neighbor = next;
                if (!corners.contains(next!)) {
                    corners.add(next!);
                }
            }
            if (!hasTwo) {
                return null;
            }
        }
        return corners;
    }

    private haveDifferentDirections(spokes: ArrayList<_PolyhedralBoundedSolidHalfEdge>): boolean {
        let i: number;
        let j: number;

        for (i = 0; i < spokes.size(); i++) {
            for (j = 0; j < i; j++) {
                let u: Vector3Dd = _SetOperationNeighborhood.vectorOf(spokes.get(i));
                let v: Vector3Dd = _SetOperationNeighborhood.vectorOf(spokes.get(j));
                if (
                    u.crossProduct(v).length() >
                    2.0 *
                        _PolyhedralBoundedSolidSetIntersector.reach(this.ctx.reachFactor) *
                        Math.max(u.length(), v.length())
                ) {
                    return true;
                }
            }
        }
        return false;
    }

    /** Spokes of either face that go along both faces. */
    private sharedSpokes(
        contact: _Contact,
        faceOfA: _PolyhedralBoundedSolidFace,
        faceOfB: _PolyhedralBoundedSolidFace,
    ): ArrayList<_PolyhedralBoundedSolidHalfEdge> {
        let shared: ArrayList<_PolyhedralBoundedSolidHalfEdge> = new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

        this.addSharedSpokes(
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
            faceOfA,
            faceOfB,
            shared,
        );
        this.addSharedSpokes(
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            faceOfB,
            faceOfA,
            shared,
        );
        return shared;
    }

    private addSharedSpokes(
        side: _SetOperationNeighborhood,
        own: _PolyhedralBoundedSolidFace,
        other: _PolyhedralBoundedSolidFace,
        shared: ArrayList<_PolyhedralBoundedSolidHalfEdge>,
    ): void {
        let i: number;

        for (i = 0; i < side.spokes.size(); i++) {
            if (
                (side.faceOfSector(i) === own || side.faceOfSector(side.nextSector(i)) === own) &&
                this.touches(side.spokeEnd(i), other)
            ) {
                shared.add(side.spokes.get(i));
            }
        }
    }

    private static areCoplanar(
        contact: _Contact,
        faceOfA: _PolyhedralBoundedSolidFace,
        faceOfB: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;

        for (i = 0; i < contact.coplanarOfA.size(); i++) {
            if (contact.coplanarOfA.get(i) === faceOfA && contact.coplanarOfB.get(i) === faceOfB) {
                return true;
            }
        }
        return false;
    }

    private static sectorsAreCoplanar(contact: _Contact, solid: number, sector: number, otherSector: number): boolean {
        let own: _PolyhedralBoundedSolidFace = contact.side[solid]!.faceOfSector(sector);
        let other: _PolyhedralBoundedSolidFace = contact.side[1 - solid]!.faceOfSector(otherSector);

        return solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.A
            ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contact, own, other)
            : _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contact, other, own);
    }

    /**
    Side of the plane of a sector on which a spoke of the other solid goes:
    1 outwards, -1 inwards, 0 along it. What generate found in contact with
    the face goes along it.
    */
    private sideOfSpoke(
        own: _SetOperationNeighborhood,
        spoke: number,
        other: _SetOperationNeighborhood,
        otherSector: number,
    ): number {
        if (this.touches(own.spokeEnd(spoke), other.faceOfSector(otherSector))) {
            return 0;
        }
        return Math.sign(own.spokeVectors.get(spoke).dotProduct(other.normals.get(otherSector)));
    }

    //= Rays of the curve ==================================================

    private findRays(contact: _Contact): void {
        let a: _SetOperationNeighborhood = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;
        let b: _SetOperationNeighborhood = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!;
        let meetings: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();
        let i: number;
        let j: number;

        for (i = 0; i < a.spokes.size(); i++) {
            j = this.spokeAlong(a, i, b);
            if (j >= 0) {
                meetings.add(this.meeting(contact, a.spokeVectors.get(i), i, true, j, true));
                continue;
            }
            j = this.sectorAlong(a, i, b);
            if (j >= 0) {
                meetings.add(this.meeting(contact, a.spokeVectors.get(i), i, true, j, false));
            }
        }
        for (j = 0; j < b.spokes.size(); j++) {
            if (this.spokeAlong(b, j, a) < 0) {
                i = this.sectorAlong(b, j, a);
                if (i >= 0) {
                    meetings.add(this.meeting(contact, b.spokeVectors.get(j), i, false, j, true));
                }
            }
        }
        for (i = 0; i < a.numberOfSectors(); i++) {
            for (j = 0; j < b.numberOfSectors(); j++) {
                this.addCrossing(contact, i, j, 1, meetings);
                this.addCrossing(contact, i, j, -1, meetings);
            }
        }

        for (i = 0; i < meetings.size(); i++) {
            let ray: _SetOperationCurveRay = meetings.get(i);
            let crossesA =
                ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] !==
                ray.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A];
            let crossesB =
                ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] !==
                ray.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B];
            if (crossesA !== crossesB) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two solids disagree about the " + "intersection curve at " + ray.position,
                );
            }
            if (crossesA) {
                contact.around.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A).add(ray);
                contact.around.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B).add(ray);
            } else if (
                this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                ) &&
                this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                )
            ) {
                throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(ray.position, "along an edge");
            }
        }
        this.sortAround(contact, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
        this.sortAround(contact, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B);
        if (contact.around.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A).isEmpty()) {
            this.checkIsolatedContact(contact, meetings);
        } else {
            this.checkSingleNeighborhood(contact);
        }
    }

    /** Spoke of `other` with the same two ends as that of `own`, or -1. */
    private spokeAlong(own: _SetOperationNeighborhood, spoke: number, other: _SetOperationNeighborhood): number {
        let end = this.vertexContacts.get(own.spokeEnd(spoke)) ?? null;
        let i: number;

        for (i = 0; end !== null && i < other.spokes.size(); i++) {
            if (other.spokeEnd(i) === end) {
                return i;
            }
        }
        return -1;
    }

    /**
    Sector of `other` that contains the spoke of `own`, or -1. The spoke is
    along none of the spokes of `other`. Its end touches the face: generate
    has divided the edges where they leave it.
    */
    private sectorAlong(own: _SetOperationNeighborhood, spoke: number, other: _SetOperationNeighborhood): number {
        let vector: Vector3Dd = own.spokeVectors.get(spoke);
        let best = Double.MAX_VALUE;
        let found = -1;
        let i: number;

        for (i = 0; i < other.numberOfSectors(); i++) {
            let distance = Math.abs(vector.dotProduct(other.normals.get(i)));
            if (
                distance < best &&
                this.touches(own.spokeEnd(spoke), other.faceOfSector(i)) &&
                other.sectorContains(i, vector)
            ) {
                best = distance;
                found = i;
            }
        }
        return found;
    }

    private meeting(
        contact: _Contact,
        vector: Vector3Dd,
        placeA: number,
        alongSpokeA: boolean,
        placeB: number,
        alongSpokeB: boolean,
    ): _SetOperationCurveRay {
        let ray: _SetOperationCurveRay = new _SetOperationCurveRay(
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.position,
            new Vector3Dd(vector).normalized(),
        );
        let k: number;

        ray.place[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = placeA;
        ray.place[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = placeB;
        ray.alongSpoke[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = alongSpokeA;
        ray.alongSpoke[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = alongSpokeB;
        for (k = 0; k < 2; k++) {
            if (!ray.alongSpoke[k]) {
                ray.angle[k] = contact.side[k]!.angleInSector(ray.place[k]!, ray.direction);
                ray.face[k] = contact.side[k]!.faceOfSector(ray.place[k]!);
            }
        }
        if (alongSpokeA) {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.nameEdge(
                ray,
                _SetOperationCurveRay.ALONG_EDGE_OF_A,
                contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.spokes.get(placeA),
            );
        } else if (alongSpokeB) {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.nameEdge(
                ray,
                _SetOperationCurveRay.ALONG_EDGE_OF_B,
                contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.spokes.get(placeB),
            );
        } else {
            ray.segmentKind = _SetOperationCurveRay.ACROSS_TWO_FACES;
            ray.segmentId1 = ray.face[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.id;
            ray.segmentId2 = ray.face[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.id;
        }
        if (alongSpokeA || alongSpokeB) {
            this.classifySides(contact, ray);
        }
        return ray;
    }

    private static nameEdge(ray: _SetOperationCurveRay, kind: number, he: _PolyhedralBoundedSolidHalfEdge): void {
        let first = he.startingVertex.id;
        let second = he.next()!.startingVertex.id;

        ray.segmentKind = kind;
        ray.segmentId1 = Math.min(first, second);
        ray.segmentId2 = Math.max(first, second);
    }

    /**
    Adds the line of sector `i` of A and sector `j` of B, in one of its two
    directions, when it goes through the inside of both. On each solid it
    leaves the spokes of the sector on the two sides of the plane of the
    other one, so only the sides are looked at.
    */
    private addCrossing(
        contact: _Contact,
        i: number,
        j: number,
        sign: number,
        meetings: ArrayList<_SetOperationCurveRay>,
    ): void {
        if (
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorsAreCoplanar(
                contact,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                i,
                j,
            ) ||
            !this.crosses(contact, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A, i, j, sign) ||
            !this.crosses(contact, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B, j, i, -sign)
        ) {
            return;
        }
        let ray: _SetOperationCurveRay = this.meeting(
            contact,
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.normals.get(i)
                .crossProduct(contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.normals.get(j))
                .multiply(sign),
            i,
            false,
            j,
            false,
        );
        ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = sign > 0;
        ray.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = sign < 0;
        ray.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = sign < 0;
        ray.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = sign > 0;
        meetings.add(ray);
    }

    /**
    True when the sector of `solid` contains the direction `sign` times its
    normal by the one of the sector of the other solid.
    */
    private crosses(contact: _Contact, solid: number, sector: number, otherSector: number, sign: number): boolean {
        let own: _SetOperationNeighborhood = contact.side[solid]!;
        let other: _SetOperationNeighborhood = contact.side[1 - solid]!;

        if (own.face !== null) {
            return true;
        }
        let afterOwnSpoke = sign * this.sideOfSpoke(own, sector, other, otherSector) > 0;
        let beforePreviousSpoke = sign * this.sideOfSpoke(own, own.previousSpoke(sector), other, otherSector) < 0;
        return own.angleOfSector(sector) > Math.PI + _PolyhedralBoundedSolidSetNeighborhoodClassifier.STRAIGHT
            ? afterOwnSpoke || beforePreviousSpoke
            : afterOwnSpoke && beforePreviousSpoke;
    }

    //= Section perpendicular to a ray =====================================

    /**
    Classifies the surface of both solids next to a ray along an edge. In
    the section perpendicular to the ray the surface of each solid is two
    half-planes, in walking order: the solid goes counterclockwise from the
    second one to the first one. Only their order around the ray matters.
    */
    private classifySides(contact: _Contact, ray: _SetOperationCurveRay): void {
        let axis: Vector3Dd | null = null;
        let angle: number[][] = [
            [0, 0],
            [0, 0],
        ];
        let coplanarWith: number[][] = [
            [-1, -1],
            [-1, -1],
        ];
        let k: number;
        let h: number;
        let g: number;

        for (k = 0; k < 2; k++) {
            for (h = 0; h < 2; h++) {
                let halfPlane: Vector3Dd = _PolyhedralBoundedSolidSetNeighborhoodClassifier.halfPlane(
                    contact.side[k]!,
                    ray,
                    k,
                    h,
                );
                if (axis === null) {
                    axis = halfPlane;
                }
                angle[k]![h] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.turn(axis, halfPlane, ray.direction);
            }
        }
        for (h = 0; h < 2; h++) {
            for (g = 0; g < 2; g++) {
                let i = _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(
                    contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                    ray,
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    h,
                );
                let j = _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(
                    contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                    ray,
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    g,
                );
                let isSame =
                    contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.normals.get(i).dotProduct(
                        contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.normals.get(j),
                    ) > 0.0;
                let difference = _PolyhedralBoundedSolidSetNeighborhoodClassifier.wrapped(
                    angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h]! -
                        angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]![g]!,
                );
                if (Math.abs(difference) > _PolyhedralBoundedSolidSetNeighborhoodClassifier.NEARLY_PARALLEL) {
                    continue;
                }
                if (
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorsAreCoplanar(
                        contact,
                        _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                        i,
                        j,
                    )
                ) {
                    angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h] =
                        angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]![g]!;
                    coplanarWith[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h] = isSame
                        ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_SAME
                        : _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_OPPOSITE;
                    coplanarWith[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]![g] =
                        coplanarWith[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h]!;
                    continue;
                }
                // Outwards of B is counterclockwise of its first half-plane
                // and clockwise of the second one
                let side = this.sideOfHalfPlane(contact, ray, h, i, j);
                if ((g === 0 ? side : -side) * difference < 0.0) {
                    angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h] =
                        angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]![g]! - difference;
                }
            }
        }
        for (k = 0; k < 2; k++) {
            ray.insideBefore[k] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.countsAsInside(
                k,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.stateOf(angle, coplanarWith, k, 0),
                this.operation,
            );
            ray.insideAfter[k] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.countsAsInside(
                k,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.stateOf(angle, coplanarWith, k, 1),
                this.operation,
            );
        }
    }

    private static stateOf(angle: number[][], coplanarWith: number[][], solid: number, which: number): number {
        let other: number[] = angle[1 - solid]!;

        if (coplanarWith[solid]![which]! >= 0) {
            return coplanarWith[solid]![which]!;
        }
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.positive(angle[solid]![which]! - other[1]!) <
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.positive(other[0]! - other[1]!)
            ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.IN
            : _PolyhedralBoundedSolidSetNeighborhoodClassifier.OUT;
    }

    private static sectorOf(
        side: _SetOperationNeighborhood,
        ray: _SetOperationCurveRay,
        solid: number,
        which: number,
    ): number {
        return which === 1 && ray.alongSpoke[solid] ? side.nextSector(ray.place[solid]!) : ray.place[solid]!;
    }

    private static halfPlane(
        side: _SetOperationNeighborhood,
        ray: _SetOperationCurveRay,
        solid: number,
        which: number,
    ): Vector3Dd {
        let normal: Vector3Dd = side.normals.get(
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(side, ray, solid, which),
        );

        return (which === 0 ? normal.crossProduct(ray.direction) : ray.direction.crossProduct(normal)).normalized();
    }

    /**
    Side of the plane of sector `j` of B on which half-plane `which` of A
    lies, taken from the other spoke of its sector `i`; 0 when that spoke
    does not tell.
    */
    private sideOfHalfPlane(
        contact: _Contact,
        ray: _SetOperationCurveRay,
        which: number,
        i: number,
        j: number,
    ): number {
        let a: _SetOperationNeighborhood = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;

        if (!ray.alongSpoke[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]) {
            return 0;
        }
        let angle = a.angleOfSector(i);
        if (Math.abs(angle - Math.PI) < _PolyhedralBoundedSolidSetNeighborhoodClassifier.STRAIGHT) {
            return 0;
        }
        let side = this.sideOfSpoke(
            a,
            which === 0 ? a.previousSpoke(i) : i,
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            j,
        );
        return angle < Math.PI ? side : -side;
    }

    private static positive(angle: number): number {
        return angle < 0.0 ? angle + 2.0 * Math.PI : angle;
    }

    private static wrapped(angle: number): number {
        if (angle > Math.PI) {
            return angle - 2.0 * Math.PI;
        }
        return angle <= -Math.PI ? angle + 2.0 * Math.PI : angle;
    }

    /** Counterclockwise angle about `axis` between two directions. */
    private static turn(from: Vector3Dd, to: Vector3Dd, axis: Vector3Dd): number {
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.positive(
            Math.atan2(axis.crossProduct(from).dotProduct(to), from.dotProduct(to)),
        );
    }

    /**
    Side on which a part of the surface of `solid` is counted. Surface on
    the surface of the other solid is counted so that the result has one
    copy of it when it belongs to the result and none otherwise
    ([MANT1988] Sec. 15.6.2, Program 15.10). This is the same as growing A a
    little for the union and shrinking it for the other operations.
    */
    public static countsAsInside(solid: number, state: number, op: number): boolean {
        if (
            state === _PolyhedralBoundedSolidSetNeighborhoodClassifier.IN ||
            state === _PolyhedralBoundedSolidSetNeighborhoodClassifier.OUT
        ) {
            return state === _PolyhedralBoundedSolidSetNeighborhoodClassifier.IN;
        }
        if (op === _PolyhedralBoundedSolidOperator.UNION) {
            return (
                solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.B ||
                state === _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_OPPOSITE
            );
        }
        return (
            solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.A &&
            state === _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_SAME
        );
    }

    /**
    {@link #countsAsInside} for surface on the surface of the other solid.
    */
    public static sharedSurfaceCountsAsInside(solid: number, sameOrientation: boolean, op: number): boolean {
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.countsAsInside(
            solid,
            sameOrientation
                ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_SAME
                : _PolyhedralBoundedSolidSetNeighborhoodClassifier.ON_OPPOSITE,
            op,
        );
    }

    /** True when the result takes that part of the surface of `solid`. */
    public static isKept(solid: number, inside: boolean, op: number): boolean {
        return (
            inside ===
            (solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.A
                ? op === _PolyhedralBoundedSolidOperator.INTERSECTION
                : op !== _PolyhedralBoundedSolidOperator.UNION)
        );
    }

    private keeps(solid: number, inside: boolean): boolean {
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(solid, inside, this.operation);
    }

    //= Order of the rays around each neighborhood =========================

    private static comesBefore(first: _SetOperationCurveRay, second: _SetOperationCurveRay, solid: number): boolean {
        if (first.place[solid] !== second.place[solid]) {
            return first.place[solid]! < second.place[solid]!;
        }
        if (first.alongSpoke[solid] !== second.alongSpoke[solid]) {
            return second.alongSpoke[solid]!;
        }
        return first.angle[solid]! > second.angle[solid]!;
    }

    private sortAround(contact: _Contact, solid: number): void {
        let rays: ArrayList<_SetOperationCurveRay> = contact.around.get(solid);
        let n = rays.size();
        let i: number;
        let j: number;

        for (i = 1; i < n; i++) {
            let ray: _SetOperationCurveRay = rays.get(i);
            for (
                j = i;
                j > 0 && _PolyhedralBoundedSolidSetNeighborhoodClassifier.comesBefore(ray, rays.get(j - 1), solid);
                j--
            ) {
                rays.set(j, rays.get(j - 1));
            }
            rays.set(j, ray);
        }
        for (i = 0; i < n; i++) {
            if (rays.get(i).insideAfter[solid] !== rays.get((i + 1) % n).insideBefore[solid]) {
                throw new SolidOperationFailedException(
                    "Boolean operation: inconsistent sides around the " +
                        "contact point " +
                        rays.get(i).position +
                        " of solid " +
                        (solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.A ? "A" : "B"),
                );
            }
        }
    }

    //= Contacts that make the result non-manifold =========================

    private static touching(point: Vector3Dd, how: string): NonManifoldBooleanResultException {
        return new NonManifoldBooleanResultException(
            "The parts of the two solids that make the result touch only " +
                how +
                " at " +
                point +
                ": the result is non-manifold; rejected",
        );
    }

    /**
    A contact that the curve does not pass through. The whole neighborhood
    of each solid is on one side; when the result takes both, it has two
    sheets of surface at the point.
    */
    private checkIsolatedContact(contact: _Contact, meetings: ArrayList<_SetOperationCurveRay>): void {
        let insideA: boolean;
        let insideB: boolean;

        if (!meetings.isEmpty()) {
            // Kept on both sides has been rejected for each meeting
            return;
        }
        insideA = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.pointsInside(
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.directionInSector(0, 0.5),
        );
        insideB = contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.pointsInside(
            contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.directionInSector(0, 0.5),
        );
        if (
            this.keeps(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A, insideA) &&
            this.keeps(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B, insideB)
        ) {
            throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(
                contact.side[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.position,
                "at a point",
            );
        }
    }

    /**
    The sectors that the result takes from both solids are linked by the
    rays. They must make one neighborhood: with more than one, sheets of
    surface that are not joined meet at the point.
    */
    private checkSingleNeighborhood(contact: _Contact): void {
        let aroundA: ArrayList<_SetOperationCurveRay> = contact.around.get(
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
        );
        let start: _SetOperationCurveRay = aroundA.get(0);
        let ray: _SetOperationCurveRay = start;
        let steps = 0;

        do {
            ray = this.acrossKept(contact, ray, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
            ray = this.acrossKept(contact, ray, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B);
            steps += 2;
        } while (ray !== start && steps <= aroundA.size());
        if (steps !== aroundA.size()) {
            throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(start.position, "at a point");
        }
    }

    /** The ray at the other end of the kept sectors next to `ray`. */
    private acrossKept(contact: _Contact, ray: _SetOperationCurveRay, solid: number): _SetOperationCurveRay {
        let rays: ArrayList<_SetOperationCurveRay> = contact.around.get(solid);
        let i = rays.indexOf(ray);
        let n = rays.size();

        return this.keeps(solid, ray.insideAfter[solid]!) ? rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
    }

    //= Null edges =========================================================

    private insertNullEdges(contact: _Contact): void {
        let aroundA: ArrayList<_SetOperationCurveRay> = contact.around.get(
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
        );
        let aroundB: ArrayList<_SetOperationCurveRay> = contact.around.get(
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
        );
        let tokens: ArrayList<ArrayList<_Token>> = new ArrayList<ArrayList<_Token>>();
        let center: (_PolyhedralBoundedSolidVertex | null)[] = new Array<_PolyhedralBoundedSolidVertex | null>(2).fill(
            null,
        );
        let k: number;

        if (aroundA.isEmpty()) {
            return;
        }
        for (k = 0; k < 2; k++) {
            tokens.add(_PolyhedralBoundedSolidSetNeighborhoodClassifier.tokensAround(contact, k));
            center[k] =
                contact.vertex[k] !== null
                    ? contact.vertex[k]!
                    : this.pointInsideFace(k, contact.side[k]!, tokens.get(k));
        }
        while (!aroundA.isEmpty()) {
            let pair: number[] = this.findPair(aroundA, aroundB);
            let first: _SetOperationCurveRay = aroundA.get(pair[0]!);
            let second: _SetOperationCurveRay = aroundA.get((pair[0]! + 1) % aroundA.size());
            let firstB: _SetOperationCurveRay = pair[1] === 1 ? first : second;
            let secondB: _SetOperationCurveRay = pair[1] === 1 ? second : first;

            center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = this.separate(
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                tokens.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A),
                first,
                second,
                center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
            );
            center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = this.separate(
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                tokens.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B),
                firstB,
                secondB,
                center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            );
            this.ctx.sonea!.add(first.end[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.parentEdge!);
            this.ctx.soneb!.add(first.end[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.parentEdge!);
            this.ctx.rays.add(first);
            this.ctx.rays.add(second);
            aroundA.removeElement(first);
            aroundA.removeElement(second);
            aroundB.removeElement(first);
            aroundB.removeElement(second);
            this.ctx.insideByVertex.set(
                center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                first.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
            );
            this.ctx.insideByVertex.set(
                center[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                firstB.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            );
        }
    }

    /**
    Two rays next to each other around both neighborhoods, so that the part
    between them can be separated on each solid without crossing the rest
    of the curve.
    @return index in `aroundA` of the first one, the second being the next;
            and 1 when they come in the same order around B, -1 when they
            come in the opposite one
    */
    private findPair(aroundA: ArrayList<_SetOperationCurveRay>, aroundB: ArrayList<_SetOperationCurveRay>): number[] {
        let n = aroundA.size();
        let found: number[] | null = null;
        let i: number;
        let order: number;

        for (i = 0; i < n; i++) {
            let first: _SetOperationCurveRay = aroundA.get(i);
            let second: _SetOperationCurveRay = aroundA.get((i + 1) % n);
            let j = aroundB.indexOf(first);
            for (order = 1; order >= -1; order -= 2) {
                if (aroundB.get((j + order + n) % n) !== second) {
                    continue;
                }
                // Better when the result takes one of the two parts
                // between the rays: the null edge then joins that part to
                // the rest, and the vertex of the result stays one.
                let keptA = this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    first.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                );
                let keptB = this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    order === 1
                        ? first.insideAfter[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!
                        : first.insideBefore[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                );
                if (keptA !== keptB) {
                    return [i, order];
                }
                if (found === null) {
                    found = [i, order];
                }
            }
        }
        if (found === null) {
            throw new SolidOperationFailedException(
                "Boolean operation: the intersection curve crosses itself " + "at " + aroundA.get(0).position,
            );
        }
        return found;
    }

    /**
    The spokes and rays around a neighborhood, in walking order. An edge
    along which the curve runs stays with the surface inside the other
    solid: the ray goes to its other side. The choice is free, but it must
    be the same at the two ends of the edge.
    */
    private static tokensAround(contact: _Contact, solid: number): ArrayList<_Token> {
        let side: _SetOperationNeighborhood = contact.side[solid]!;
        let rays: ArrayList<_SetOperationCurveRay> = contact.around.get(solid);
        let tokens: ArrayList<_Token> = new ArrayList<_Token>();
        let next = 0;
        let i: number;

        for (i = 0; i < side.numberOfSectors(); i++) {
            while (next < rays.size() && rays.get(next).place[solid] === i && !rays.get(next).alongSpoke[solid]) {
                tokens.add(new _Token(null, rays.get(next)));
                next++;
            }
            let along: _SetOperationCurveRay | null =
                next < rays.size() && rays.get(next).place[solid] === i ? rays.get(next) : null;
            if (along !== null) {
                next++;
                if (!along.insideBefore[solid]) {
                    tokens.add(new _Token(null, along));
                }
            }
            if (side.face === null) {
                tokens.add(new _Token(side.spokes.get(i), null));
            }
            if (along !== null && along.insideBefore[solid]) {
                tokens.add(new _Token(null, along));
            }
        }
        return tokens;
    }

    private nextVertexId(solid: number): number {
        return _PolyhedralBoundedSolidIdNamespace.nextVertexId(
            this.solids[solid]!,
            this.solids[1 - solid]!,
            _PolyhedralBoundedSolidOperator.idNamespace,
        );
    }

    /**
    Adds a vertex inside a face, as a ring of its own, and its only
    half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
    */
    private pointInsideFace(
        solid: number,
        side: _SetOperationNeighborhood,
        tokens: ArrayList<_Token>,
    ): _PolyhedralBoundedSolidVertex {
        let he: _PolyhedralBoundedSolidHalfEdge = side.face!.boundariesList.get(0)!.boundaryStartHalfEdge!;

        PolyhedralBoundedSolidEulerOperators.lmev(this.solids[solid]!, he, he, this.nextVertexId(solid), side.position);
        he = he.previous()!;
        PolyhedralBoundedSolidEulerOperators.lkemr(this.solids[solid]!, he.mirrorHalfEdge(), he);
        tokens.add(new _Token(he, null));
        return he.startingVertex;
    }

    private static indexOf(tokens: ArrayList<_Token>, ray: _SetOperationCurveRay): number {
        let i: number;

        for (i = 0; i < tokens.size(); i++) {
            if (tokens.get(i).ray === ray) {
                return i;
            }
        }
        return -1;
    }

    /**
    Separates with a null edge what is between the rays `first` and
    `second` around a vertex from the rest, and replaces it in `tokens` by
    the null edge. No other ray is between them.
    @return the vertex that stays with the rest
    */
    private separate(
        solid: number,
        tokens: ArrayList<_Token>,
        first: _SetOperationCurveRay,
        second: _SetOperationCurveRay,
        center: _PolyhedralBoundedSolidVertex,
    ): _PolyhedralBoundedSolidVertex {
        let rest: ArrayList<_Token> = new ArrayList<_Token>();
        let firstInside: _PolyhedralBoundedSolidHalfEdge | null = null;
        let firstOutside: _PolyhedralBoundedSolidHalfEdge | null = null;
        let toRest: _PolyhedralBoundedSolidHalfEdge;
        let n = tokens.size();
        let start = _PolyhedralBoundedSolidSetNeighborhoodClassifier.indexOf(tokens, first);
        let between = true;
        let i: number;

        for (i = 1; i < n; i++) {
            let token: _Token = tokens.get((start + i) % n);
            if (token.ray === second) {
                between = false;
                continue;
            }
            if (between) {
                if (firstInside === null) {
                    firstInside = token.halfEdge;
                }
                continue;
            }
            if (firstOutside === null) {
                firstOutside = token.halfEdge;
            }
            rest.add(token);
        }

        let isStrut = firstInside === null || firstOutside === null;
        let from: _PolyhedralBoundedSolidHalfEdge = firstInside !== null ? firstInside : firstOutside!;
        let to: _PolyhedralBoundedSolidHalfEdge = firstOutside !== null ? firstOutside : firstInside!;
        PolyhedralBoundedSolidEulerOperators.lmev(
            this.solids[solid]!,
            from,
            to,
            this.nextVertexId(solid),
            center.position,
        );
        toRest = to.previous()!;

        // `toRest` starts at the new vertex. The new vertex takes what is
        // between the rays, except when that is everything the vertex had:
        // then the new one stays alone with the rest.
        let fromRest: _PolyhedralBoundedSolidHalfEdge = toRest.mirrorHalfEdge()!;
        if (isStrut && firstInside !== null) {
            fromRest = toRest;
            toRest = fromRest.mirrorHalfEdge()!;
        }
        first.end[solid] = fromRest;
        second.end[solid] = toRest;
        this.ctx.insideByVertex.set(toRest.startingVertex, first.insideAfter[solid]!);
        tokens.clear();
        tokens.add(new _Token(fromRest, null));
        for (i = 0; i < rest.size(); i++) {
            // A vertex without edges gives its half-edge to the null edge
            if (rest.get(i).halfEdge !== fromRest) {
                tokens.add(rest.get(i));
            }
        }
        return fromRest.startingVertex;
    }
}

/** A contact point: its neighborhoods and the rays around each one. */
class _Contact {
    public readonly side: (_SetOperationNeighborhood | null)[] = new Array<_SetOperationNeighborhood | null>(2).fill(
        null,
    );
    public readonly vertex: (_PolyhedralBoundedSolidVertex | null)[] = new Array<_PolyhedralBoundedSolidVertex | null>(
        2,
    ).fill(null);
    public face: _PolyhedralBoundedSolidFace | null = null;
    public readonly around: ArrayList<ArrayList<_SetOperationCurveRay>> = new ArrayList<
        ArrayList<_SetOperationCurveRay>
    >();

    /** Faces of A, and the face of B on the same plane for each one. */
    public readonly coplanarOfA: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
    public readonly coplanarOfB: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();

    public constructor() {
        this.around.add(new ArrayList<_SetOperationCurveRay>());
        this.around.add(new ArrayList<_SetOperationCurveRay>());
    }

    public addCoplanarFaces(faceOfA: _PolyhedralBoundedSolidFace, faceOfB: _PolyhedralBoundedSolidFace): void {
        this.coplanarOfA.add(faceOfA);
        this.coplanarOfB.add(faceOfB);
    }

    public buildNeighborhoods(normals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>): void {
        let k: number;

        for (k = 0; k < 2; k++) {
            this.side[k] =
                this.vertex[k] !== null
                    ? new _SetOperationNeighborhood(this.vertex[k]!, normals)
                    : new _SetOperationNeighborhood(this.face!, normals, this.vertex[1 - k]!.position);
        }
    }
}

/**
What is found walking around a vertex while null edges are inserted:
a half-edge that starts at it, or a ray in one of its corners.
*/
class _Token {
    public readonly halfEdge: _PolyhedralBoundedSolidHalfEdge | null;
    public readonly ray: _SetOperationCurveRay | null;

    public constructor(halfEdge: _PolyhedralBoundedSolidHalfEdge | null, ray: _SetOperationCurveRay | null) {
        this.halfEdge = halfEdge;
        this.ray = ray;
    }
}
