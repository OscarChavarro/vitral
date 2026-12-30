//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { Double } from "../../../../../../../../java/lang/Double.js";
import { ArrayList } from "../../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    /// BORROW: operand solid of the caller, edited in place
    private readonly solidsRef: PolyhedralBoundedSolid[];
    private readonly ctx: _SetOperationContext;
    private readonly faceNormals: Map<_PolyhedralBoundedSolidFace, Vector3Dd> = new Map<
        _PolyhedralBoundedSolidFace,
        Vector3Dd
    >();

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

    /// ARENA: contact of the classifier; released with it
    private readonly contactOf: Map<_PolyhedralBoundedSolidVertex | null, _Contact> = new Map<
        _PolyhedralBoundedSolidVertex | null,
        _Contact
    >();

    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place
    private constructor(
        op: number,
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
        ctx: _SetOperationContext,
    ) {
        super();
        this.operation = op;
        this.solidsRef = [solidARef, solidBRef];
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
    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place
    public static classify(
        op: number,
        solidARef: PolyhedralBoundedSolid,
        solidBRef: PolyhedralBoundedSolid,
        ctx: _SetOperationContext,
    ): void {
        let classifier: _PolyhedralBoundedSolidSetNeighborhoodClassifier =
            new _PolyhedralBoundedSolidSetNeighborhoodClassifier(op, solidARef, solidBRef, ctx);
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

        for (i = 0; i < this.ctx.getSonvv()!.size(); i++) {
            let found: _PolyhedralBoundedSolidSetOperatorVertexVertex = this.ctx.getSonvv()!.get(i);
            if (!this.isFree(found.getVa()!) || !this.isFree(found.getVb()!)) {
                continue;
            }
            this.vertexContacts.set(found.getVa()!, found.getVb()!);
            this.vertexContacts.set(found.getVb()!, found.getVa()!);
            /// ARENA: contact of the classifier; released with it
            let contactRef: _Contact = new _Contact();
            contactRef.getVertex()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = found.getVa();
            contactRef.getVertex()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = found.getVb();
            contacts.add(contactRef);
        }
        for (i = 0; i < this.ctx.getSonva()!.size(); i++) {
            this.addVertexOnFace(
                this.ctx.getSonva()!.get(i),
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                contacts,
            );
        }
        for (i = 0; i < this.ctx.getSonvb()!.size(); i++) {
            this.addVertexOnFace(
                this.ctx.getSonvb()!.get(i),
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                contacts,
            );
        }
        for (i = 0; i < contacts.size(); i++) {
            /// BORROW: element of `contacts`; valid in this function
            let contactRef: _Contact = contacts.get(i);
            contactRef.buildNeighborhoods(this.faceNormals);
            this.contactOf.set(contactRef.getVertex()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!, contactRef);
            this.contactOf.set(contactRef.getVertex()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!, contactRef);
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
    /// BORROW: `vRef`: valid during the call
    private isFree(vRef: _PolyhedralBoundedSolidVertex): boolean {
        return !this.vertexContacts.has(vRef) && !this.faceContacts.has(vRef);
    }

    private addVertexOnFace(
        found: _PolyhedralBoundedSolidSetOperatorVertexFace,
        solidOfVertex: number,
        contacts: ArrayList<_Contact>,
    ): void {
        if (!this.isFree(found.getV()!)) {
            return;
        }
        this.faceContacts.set(found.getV()!, found.getF()!);
        /// ARENA: contact of the classifier; released with it
        let contactRef: _Contact = new _Contact();
        contactRef.getVertex()[solidOfVertex] = found.getV();
        contactRef.setFace(found.getF());
        contacts.add(contactRef);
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

    //= Relative position of two sectors ===================================

    /**
    Finds the pairs of faces that lie on one plane where they overlap around
    a contact. The overlap is a polygon, and the two faces are on one plane
    there when all its corners are contacts. Away from it the faces can be
    apart, when there is a small angle between them.
    */
    /// ARENA: `contactRef`: contact of the classifier; released with it
    private findCoplanarFaces(contactRef: _Contact): void {
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let aRef: _SetOperationNeighborhood = contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let bRef: _SetOperationNeighborhood = contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!;
        let i: number;
        let j: number;
        let k: number;

        for (i = 0; i < aRef.numberOfSectors(); i++) {
            for (j = 0; j < bRef.numberOfSectors(); j++) {
                /// BORROW: result of `_SetOperationNeighborhood.faceOfSector`; valid in this function
                let faceOfARef: _PolyhedralBoundedSolidFace = aRef.faceOfSector(i);
                /// BORROW: result of `_SetOperationNeighborhood.faceOfSector`; valid in this function
                let faceOfBRef: _PolyhedralBoundedSolidFace = bRef.faceOfSector(j);
                let sine = aRef.getNormals().get(i).crossProduct(bRef.getNormals().get(j)).length();
                if (
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contactRef, faceOfARef, faceOfBRef) ||
                    sine >= _PolyhedralBoundedSolidSetNeighborhoodClassifier.NEARLY_PARALLEL
                ) {
                    continue;
                }
                if (
                    sine <=
                    this.ctx.getReachFactor() * _PolyhedralBoundedSolidOperator.numericContext.unitVectorTolerance()
                ) {
                    contactRef.addCoplanarFaces(faceOfARef, faceOfBRef);
                } else if (this.haveDifferentDirections(this.sharedSpokes(contactRef, faceOfARef, faceOfBRef))) {
                    let corners: ArrayList<_Contact> = this.cornersOfOverlap(contactRef, faceOfARef, faceOfBRef)!;
                    for (k = 0; corners !== null && k < corners.size(); k++) {
                        corners.get(k).addCoplanarFaces(faceOfARef, faceOfBRef);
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
    /// ARENA: `firstRef`: contact of the classifier; released with it
    /// BORROW: `faceOfARef`, `faceOfBRef`: valid during the call
    private cornersOfOverlap(
        firstRef: _Contact,
        faceOfARef: _PolyhedralBoundedSolidFace,
        faceOfBRef: _PolyhedralBoundedSolidFace,
    ): ArrayList<_Contact> | null {
        let corners: ArrayList<_Contact> = new ArrayList<_Contact>();
        let i: number;
        let j: number;

        corners.add(firstRef);
        for (i = 0; i < corners.size(); i++) {
            let shared: ArrayList<_PolyhedralBoundedSolidHalfEdge> = this.sharedSpokes(
                corners.get(i),
                faceOfARef,
                faceOfBRef,
            );
            /// BORROW: `nextRef`; valid in this function
            let neighborRef: _Contact | null = null;
            let hasTwo = false;
            for (j = 0; j < shared.size(); j++) {
                /// BORROW: element of `contactOf`; valid in this function
                let nextRef = this.contactOf.get(shared.get(j).next()!.getStartingVertex()) ?? null;
                hasTwo = hasTwo || (neighborRef !== null && nextRef !== neighborRef);
                neighborRef = nextRef;
                if (!corners.contains(nextRef!)) {
                    corners.add(nextRef!);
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
                        _PolyhedralBoundedSolidSetIntersector.reach(this.ctx.getReachFactor()) *
                        Math.max(u.length(), v.length())
                ) {
                    return true;
                }
            }
        }
        return false;
    }

    /** Spokes of either face that go along both faces. */
    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call
    private sharedSpokes(
        contactRef: _Contact,
        faceOfARef: _PolyhedralBoundedSolidFace,
        faceOfBRef: _PolyhedralBoundedSolidFace,
    ): ArrayList<_PolyhedralBoundedSolidHalfEdge> {
        let shared: ArrayList<_PolyhedralBoundedSolidHalfEdge> = new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

        this.addSharedSpokes(
            contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
            faceOfARef,
            faceOfBRef,
            shared,
        );
        this.addSharedSpokes(
            contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            faceOfBRef,
            faceOfARef,
            shared,
        );
        return shared;
    }

    /// BORROW: `sideRef`, `ownRef`, `otherRef`: valid during the call
    private addSharedSpokes(
        sideRef: _SetOperationNeighborhood,
        ownRef: _PolyhedralBoundedSolidFace,
        otherRef: _PolyhedralBoundedSolidFace,
        shared: ArrayList<_PolyhedralBoundedSolidHalfEdge>,
    ): void {
        let i: number;

        for (i = 0; i < sideRef.getSpokes().size(); i++) {
            if (
                (sideRef.faceOfSector(i) === ownRef || sideRef.faceOfSector(sideRef.nextSector(i)) === ownRef) &&
                this.touches(sideRef.spokeEnd(i), otherRef)
            ) {
                shared.add(sideRef.getSpokes().get(i));
            }
        }
    }

    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call
    private static areCoplanar(
        contactRef: _Contact,
        faceOfARef: _PolyhedralBoundedSolidFace,
        faceOfBRef: _PolyhedralBoundedSolidFace,
    ): boolean {
        let i: number;

        for (i = 0; i < contactRef.getCoplanarOfA().size(); i++) {
            if (
                contactRef.getCoplanarOfA().get(i) === faceOfARef &&
                contactRef.getCoplanarOfB().get(i) === faceOfBRef
            ) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `contactRef`: valid during the call
    private static sectorsAreCoplanar(
        contactRef: _Contact,
        solid: number,
        sector: number,
        otherSector: number,
    ): boolean {
        /// ARENA: result of `_SetOperationNeighborhood.faceOfSector`; valid in this function
        let ownRef: _PolyhedralBoundedSolidFace = contactRef.getSide()[solid]!.faceOfSector(sector);
        /// ARENA: result of `_SetOperationNeighborhood.faceOfSector`; valid in this function
        let otherRef: _PolyhedralBoundedSolidFace = contactRef.getSide()[1 - solid]!.faceOfSector(otherSector);

        return solid === _PolyhedralBoundedSolidSetNeighborhoodClassifier.A
            ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contactRef, ownRef, otherRef)
            : _PolyhedralBoundedSolidSetNeighborhoodClassifier.areCoplanar(contactRef, otherRef, ownRef);
    }

    /**
    Side of the plane of a sector on which a spoke of the other solid goes:
    1 outwards, -1 inwards, 0 along it. What generate found in contact with
    the face goes along it.
    */
    /// BORROW: `ownRef`, `otherRef`: valid during the call
    private sideOfSpoke(
        ownRef: _SetOperationNeighborhood,
        spoke: number,
        otherRef: _SetOperationNeighborhood,
        otherSector: number,
    ): number {
        if (this.touches(ownRef.spokeEnd(spoke), otherRef.faceOfSector(otherSector))) {
            return 0;
        }
        return Math.sign(ownRef.getSpokeVectors().get(spoke).dotProduct(otherRef.getNormals().get(otherSector)));
    }

    //= Rays of the curve ==================================================

    /// BORROW: `contactRef`: valid during the call
    private findRays(contactRef: _Contact): void {
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let aRef: _SetOperationNeighborhood = contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let bRef: _SetOperationNeighborhood = contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!;
        let meetings: ArrayList<_SetOperationCurveRay> = new ArrayList<_SetOperationCurveRay>();
        let i: number;
        let j: number;

        for (i = 0; i < aRef.getSpokes().size(); i++) {
            j = this.spokeAlong(aRef, i, bRef);
            if (j >= 0) {
                meetings.add(this.meeting(contactRef, aRef.getSpokeVectors().get(i), i, true, j, true));
                continue;
            }
            j = this.sectorAlong(aRef, i, bRef);
            if (j >= 0) {
                meetings.add(this.meeting(contactRef, aRef.getSpokeVectors().get(i), i, true, j, false));
            }
        }
        for (j = 0; j < bRef.getSpokes().size(); j++) {
            if (this.spokeAlong(bRef, j, aRef) < 0) {
                i = this.sectorAlong(bRef, j, aRef);
                if (i >= 0) {
                    meetings.add(this.meeting(contactRef, bRef.getSpokeVectors().get(j), i, false, j, true));
                }
            }
        }
        for (i = 0; i < aRef.numberOfSectors(); i++) {
            for (j = 0; j < bRef.numberOfSectors(); j++) {
                this.addCrossing(contactRef, i, j, 1, meetings);
                this.addCrossing(contactRef, i, j, -1, meetings);
            }
        }

        for (i = 0; i < meetings.size(); i++) {
            /// BORROW: element of `meetings`; valid in this function
            let rayRef: _SetOperationCurveRay = meetings.get(i);
            let crossesA =
                rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] !==
                rayRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A];
            let crossesB =
                rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] !==
                rayRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B];
            if (crossesA !== crossesB) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two solids disagree about the " +
                        "intersection curve at " +
                        rayRef.getPosition(),
                );
            }
            if (crossesA) {
                contactRef.getAround().get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A).add(rayRef);
                contactRef.getAround().get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B).add(rayRef);
            } else if (
                this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                ) &&
                this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                )
            ) {
                throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(rayRef.getPosition(), "along an edge");
            }
        }
        this.sortAround(contactRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
        this.sortAround(contactRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B);
        if (contactRef.getAround().get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A).isEmpty()) {
            this.checkIsolatedContact(contactRef, meetings);
        } else {
            this.checkSingleNeighborhood(contactRef);
        }
    }

    /** Spoke of `otherRef` with the same two ends as that of `ownRef`, or -1. */
    /// BORROW: `ownRef`, `otherRef`: valid during the call
    private spokeAlong(ownRef: _SetOperationNeighborhood, spoke: number, otherRef: _SetOperationNeighborhood): number {
        /// BORROW: element of `vertexContacts`; valid in this function
        let endRef = this.vertexContacts.get(ownRef.spokeEnd(spoke)) ?? null;
        let i: number;

        for (i = 0; endRef !== null && i < otherRef.getSpokes().size(); i++) {
            if (otherRef.spokeEnd(i) === endRef) {
                return i;
            }
        }
        return -1;
    }

    /**
    Sector of `otherRef` that contains the spoke of `ownRef`, or -1. The spoke is
    along none of the spokes of `otherRef`. Its end touches the face: generate
    has divided the edges where they leave it.
    */
    /// BORROW: `ownRef`, `otherRef`: valid during the call
    private sectorAlong(ownRef: _SetOperationNeighborhood, spoke: number, otherRef: _SetOperationNeighborhood): number {
        let vector: Vector3Dd = ownRef.getSpokeVectors().get(spoke);
        let best = Double.MAX_VALUE;
        let found = -1;
        let i: number;

        for (i = 0; i < otherRef.numberOfSectors(); i++) {
            let distance = Math.abs(vector.dotProduct(otherRef.getNormals().get(i)));
            if (
                distance < best &&
                this.touches(ownRef.spokeEnd(spoke), otherRef.faceOfSector(i)) &&
                otherRef.sectorContains(i, vector)
            ) {
                best = distance;
                found = i;
            }
        }
        return found;
    }

    /// BORROW: `contactRef`: valid during the call
    /// ARENA (return): ray of the set operation; released with the context
    private meeting(
        contactRef: _Contact,
        vector: Vector3Dd,
        placeA: number,
        alongSpokeA: boolean,
        placeB: number,
        alongSpokeB: boolean,
    ): _SetOperationCurveRay {
        /// ARENA: ray of the set operation; released with the context
        let rayRef: _SetOperationCurveRay = new _SetOperationCurveRay(
            contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getPosition(),
            new Vector3Dd(vector).normalized(),
        );
        let k: number;

        rayRef.getPlace()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = placeA;
        rayRef.getPlace()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = placeB;
        rayRef.getAlongSpoke()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = alongSpokeA;
        rayRef.getAlongSpoke()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = alongSpokeB;
        for (k = 0; k < 2; k++) {
            if (!rayRef.getAlongSpoke()[k]) {
                rayRef.getAngle()[k] = contactRef
                    .getSide()
                    [k]!.angleInSector(rayRef.getPlace()[k]!, rayRef.getDirection());
                rayRef.getFace()[k] = contactRef.getSide()[k]!.faceOfSector(rayRef.getPlace()[k]!);
            }
        }
        if (alongSpokeA) {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.nameEdge(
                rayRef,
                _SetOperationCurveRay.ALONG_EDGE_OF_A,
                contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getSpokes().get(placeA),
            );
        } else if (alongSpokeB) {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.nameEdge(
                rayRef,
                _SetOperationCurveRay.ALONG_EDGE_OF_B,
                contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.getSpokes().get(placeB),
            );
        } else {
            rayRef.setSegmentKind(_SetOperationCurveRay.ACROSS_TWO_FACES);
            rayRef.setSegmentId1(rayRef.getFace()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getId());
            rayRef.setSegmentId2(rayRef.getFace()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.getId());
        }
        if (alongSpokeA || alongSpokeB) {
            this.classifySides(contactRef, rayRef);
        }
        return rayRef;
    }

    /// BORROW: `rayRef`, `heRef`: valid during the call
    private static nameEdge(rayRef: _SetOperationCurveRay, kind: number, heRef: _PolyhedralBoundedSolidHalfEdge): void {
        let first = heRef.getStartingVertex().getId();
        let second = heRef.next()!.getStartingVertex().getId();

        rayRef.setSegmentKind(kind);
        rayRef.setSegmentId1(Math.min(first, second));
        rayRef.setSegmentId2(Math.max(first, second));
    }

    /**
    Adds the line of sector `i` of A and sector `j` of B, in one of its two
    directions, when it goes through the inside of both. On each solid it
    leaves the spokes of the sector on the two sides of the plane of the
    other one, so only the sides are looked at.
    */
    /// BORROW: `contactRef`: valid during the call
    private addCrossing(
        contactRef: _Contact,
        i: number,
        j: number,
        sign: number,
        meetings: ArrayList<_SetOperationCurveRay>,
    ): void {
        if (
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorsAreCoplanar(
                contactRef,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                i,
                j,
            ) ||
            !this.crosses(contactRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A, i, j, sign) ||
            !this.crosses(contactRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B, j, i, -sign)
        ) {
            return;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier.meeting`; valid in this function
        let rayRef: _SetOperationCurveRay = this.meeting(
            contactRef,
            contactRef
                .getSide()
                [_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getNormals()
                .get(i)
                .crossProduct(
                    contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.getNormals().get(j),
                )
                .multiply(sign),
            i,
            false,
            j,
            false,
        );
        rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = sign > 0;
        rayRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = sign < 0;
        rayRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = sign < 0;
        rayRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = sign > 0;
        meetings.add(rayRef);
    }

    /**
    True when the sector of `solid` contains the direction `sign` times its
    normal by the one of the sector of the other solid.
    */
    /// BORROW: `contactRef`: valid during the call
    private crosses(contactRef: _Contact, solid: number, sector: number, otherSector: number, sign: number): boolean {
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let ownRef: _SetOperationNeighborhood = contactRef.getSide()[solid]!;
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let otherRef: _SetOperationNeighborhood = contactRef.getSide()[1 - solid]!;

        if (ownRef.getFace() !== null) {
            return true;
        }
        let afterOwnSpoke = sign * this.sideOfSpoke(ownRef, sector, otherRef, otherSector) > 0;
        let beforePreviousSpoke =
            sign * this.sideOfSpoke(ownRef, ownRef.previousSpoke(sector), otherRef, otherSector) < 0;
        return ownRef.angleOfSector(sector) > Math.PI + _PolyhedralBoundedSolidSetNeighborhoodClassifier.STRAIGHT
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
    /// BORROW: `contactRef`, `rayRef`: valid during the call
    private classifySides(contactRef: _Contact, rayRef: _SetOperationCurveRay): void {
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
                    contactRef.getSide()[k]!,
                    rayRef,
                    k,
                    h,
                );
                if (axis === null) {
                    axis = halfPlane;
                }
                angle[k]![h] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.turn(
                    axis,
                    halfPlane,
                    rayRef.getDirection(),
                );
            }
        }
        for (h = 0; h < 2; h++) {
            for (g = 0; g < 2; g++) {
                let i = _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(
                    contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                    rayRef,
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    h,
                );
                let j = _PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(
                    contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                    rayRef,
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    g,
                );
                let isSame =
                    contactRef
                        .getSide()
                        [_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getNormals()
                        .get(i)
                        .dotProduct(
                            contactRef
                                .getSide()
                                [_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.getNormals()
                                .get(j),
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
                        contactRef,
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
                let side = this.sideOfHalfPlane(contactRef, rayRef, h, i, j);
                if ((g === 0 ? side : -side) * difference < 0.0) {
                    angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]![h] =
                        angle[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]![g]! - difference;
                }
            }
        }
        for (k = 0; k < 2; k++) {
            rayRef.getInsideBefore()[k] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.countsAsInside(
                k,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.stateOf(angle, coplanarWith, k, 0),
                this.operation,
            );
            rayRef.getInsideAfter()[k] = _PolyhedralBoundedSolidSetNeighborhoodClassifier.countsAsInside(
                k,
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.stateOf(angle, coplanarWith, k, 1),
                this.operation,
            );
        }
    }

    /// BORROW: `angleRef`, `coplanarWithRef`: valid during the call
    private static stateOf(angleRef: number[][], coplanarWithRef: number[][], solid: number, which: number): number {
        /// BORROW: element of `angleRef`; valid in this function
        let otherRef: number[] = angleRef[1 - solid]!;

        if (coplanarWithRef[solid]![which]! >= 0) {
            return coplanarWithRef[solid]![which]!;
        }
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.positive(angleRef[solid]![which]! - otherRef[1]!) <
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.positive(otherRef[0]! - otherRef[1]!)
            ? _PolyhedralBoundedSolidSetNeighborhoodClassifier.IN
            : _PolyhedralBoundedSolidSetNeighborhoodClassifier.OUT;
    }

    /// BORROW: `sideRef`, `rayRef`: valid during the call
    private static sectorOf(
        sideRef: _SetOperationNeighborhood,
        rayRef: _SetOperationCurveRay,
        solid: number,
        which: number,
    ): number {
        return which === 1 && rayRef.getAlongSpoke()[solid]
            ? sideRef.nextSector(rayRef.getPlace()[solid]!)
            : rayRef.getPlace()[solid]!;
    }

    /// BORROW: `sideRef`, `rayRef`: valid during the call
    private static halfPlane(
        sideRef: _SetOperationNeighborhood,
        rayRef: _SetOperationCurveRay,
        solid: number,
        which: number,
    ): Vector3Dd {
        let normal: Vector3Dd = sideRef
            .getNormals()
            .get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.sectorOf(sideRef, rayRef, solid, which));

        return (
            which === 0 ? normal.crossProduct(rayRef.getDirection()) : rayRef.getDirection().crossProduct(normal)
        ).normalized();
    }

    /**
    Side of the plane of sector `j` of B on which half-plane `which` of A
    lies, taken from the other spoke of its sector `i`; 0 when that spoke
    does not tell.
    */
    /// BORROW: `contactRef`, `rayRef`: valid during the call
    private sideOfHalfPlane(
        contactRef: _Contact,
        rayRef: _SetOperationCurveRay,
        which: number,
        i: number,
        j: number,
    ): number {
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let aRef: _SetOperationNeighborhood = contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!;

        if (!rayRef.getAlongSpoke()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]) {
            return 0;
        }
        let angle = aRef.angleOfSector(i);
        if (Math.abs(angle - Math.PI) < _PolyhedralBoundedSolidSetNeighborhoodClassifier.STRAIGHT) {
            return 0;
        }
        let side = this.sideOfSpoke(
            aRef,
            which === 0 ? aRef.previousSpoke(i) : i,
            contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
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

    /// BORROW: `firstRef`, `secondRef`: valid during the call
    private static comesBefore(
        firstRef: _SetOperationCurveRay,
        secondRef: _SetOperationCurveRay,
        solid: number,
    ): boolean {
        if (firstRef.getPlace()[solid] !== secondRef.getPlace()[solid]) {
            return firstRef.getPlace()[solid]! < secondRef.getPlace()[solid]!;
        }
        if (firstRef.getAlongSpoke()[solid] !== secondRef.getAlongSpoke()[solid]) {
            return secondRef.getAlongSpoke()[solid]!;
        }
        return firstRef.getAngle()[solid]! > secondRef.getAngle()[solid]!;
    }

    /// BORROW: `contactRef`: valid during the call
    private sortAround(contactRef: _Contact, solid: number): void {
        let rays: ArrayList<_SetOperationCurveRay> = contactRef.getAround().get(solid);
        let n = rays.size();
        let i: number;
        let j: number;

        for (i = 1; i < n; i++) {
            /// BORROW: element of `rays`; valid in this function
            let rayRef: _SetOperationCurveRay = rays.get(i);
            for (
                j = i;
                j > 0 && _PolyhedralBoundedSolidSetNeighborhoodClassifier.comesBefore(rayRef, rays.get(j - 1), solid);
                j--
            ) {
                rays.set(j, rays.get(j - 1));
            }
            rays.set(j, rayRef);
        }
        for (i = 0; i < n; i++) {
            if (rays.get(i).getInsideAfter()[solid] !== rays.get((i + 1) % n).getInsideBefore()[solid]) {
                throw new SolidOperationFailedException(
                    "Boolean operation: inconsistent sides around the " +
                        "contact point " +
                        rays.get(i).getPosition() +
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
    /// BORROW: `contactRef`: valid during the call
    private checkIsolatedContact(contactRef: _Contact, meetings: ArrayList<_SetOperationCurveRay>): void {
        let insideA: boolean;
        let insideB: boolean;

        if (!meetings.isEmpty()) {
            // Kept on both sides has been rejected for each meeting
            return;
        }
        insideA = contactRef
            .getSide()
            [_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.pointsInside(
                contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.directionInSector(0, 0.5),
            );
        insideB = contactRef
            .getSide()
            [_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.pointsInside(
                contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.directionInSector(0, 0.5),
            );
        if (
            this.keeps(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A, insideA) &&
            this.keeps(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B, insideB)
        ) {
            throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(
                contactRef.getSide()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getPosition(),
                "at a point",
            );
        }
    }

    /**
    The sectors that the result takes from both solids are linked by the
    rays. They must make one neighborhood: with more than one, sheets of
    surface that are not joined meet at the point.
    */
    /// BORROW: `contactRef`: valid during the call
    private checkSingleNeighborhood(contactRef: _Contact): void {
        let aroundA: ArrayList<_SetOperationCurveRay> = contactRef
            .getAround()
            .get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
        /// BORROW: element of `aroundA`; valid in this function
        let startRef: _SetOperationCurveRay = aroundA.get(0);
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier.acrossKept`; valid in this
        /// function
        let rayRef: _SetOperationCurveRay = startRef;
        let steps = 0;

        do {
            rayRef = this.acrossKept(contactRef, rayRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
            rayRef = this.acrossKept(contactRef, rayRef, _PolyhedralBoundedSolidSetNeighborhoodClassifier.B);
            steps += 2;
        } while (rayRef !== startRef && steps <= aroundA.size());
        if (steps !== aroundA.size()) {
            throw _PolyhedralBoundedSolidSetNeighborhoodClassifier.touching(startRef.getPosition(), "at a point");
        }
    }

    /** The ray at the other end of the kept sectors next to `rayRef`. */
    /// BORROW: `contactRef`, `rayRef`: valid during the call
    /// ARENA (return): ray of the set operation; released with the context
    private acrossKept(contactRef: _Contact, rayRef: _SetOperationCurveRay, solid: number): _SetOperationCurveRay {
        let rays: ArrayList<_SetOperationCurveRay> = contactRef.getAround().get(solid);
        let i = rays.indexOf(rayRef);
        let n = rays.size();

        return this.keeps(solid, rayRef.getInsideAfter()[solid]!) ? rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
    }

    //= Null edges =========================================================

    /// BORROW: `contactRef`: valid during the call
    private insertNullEdges(contactRef: _Contact): void {
        let aroundA: ArrayList<_SetOperationCurveRay> = contactRef
            .getAround()
            .get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A);
        let aroundB: ArrayList<_SetOperationCurveRay> = contactRef
            .getAround()
            .get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B);
        let tokens: ArrayList<ArrayList<_Token>> = new ArrayList<ArrayList<_Token>>();
        /// ARENA: vertex of the solid's `verticesList`; released with the solid
        let centerRef: (_PolyhedralBoundedSolidVertex | null)[] = new Array<_PolyhedralBoundedSolidVertex | null>(
            2,
        ).fill(null);
        let k: number;

        if (aroundA.isEmpty()) {
            return;
        }
        for (k = 0; k < 2; k++) {
            tokens.add(_PolyhedralBoundedSolidSetNeighborhoodClassifier.tokensAround(contactRef, k));
            centerRef[k] =
                contactRef.getVertex()[k] !== null
                    ? contactRef.getVertex()[k]!
                    : this.pointInsideFace(k, contactRef.getSide()[k]!, tokens.get(k));
        }
        while (!aroundA.isEmpty()) {
            let pair: number[] = this.findPair(aroundA, aroundB);
            /// BORROW: element of `aroundA`; valid in this function
            let firstRef: _SetOperationCurveRay = aroundA.get(pair[0]!);
            /// BORROW: element of `aroundA`; valid in this function
            let secondRef: _SetOperationCurveRay = aroundA.get((pair[0]! + 1) % aroundA.size());
            /// BORROW: `firstRef`, `secondRef`; valid in this function
            let firstBRef: _SetOperationCurveRay = pair[1] === 1 ? firstRef : secondRef;
            /// BORROW: `secondRef`, `firstRef`; valid in this function
            let secondBRef: _SetOperationCurveRay = pair[1] === 1 ? secondRef : firstRef;

            centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A] = this.separate(
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                tokens.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.A),
                firstRef,
                secondRef,
                centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
            );
            centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B] = this.separate(
                _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                tokens.get(_PolyhedralBoundedSolidSetNeighborhoodClassifier.B),
                firstBRef,
                secondBRef,
                centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
            );
            this.ctx
                .getSonea()!
                .add(firstRef.getEnd()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!.getParentEdge()!);
            this.ctx
                .getSoneb()!
                .add(firstRef.getEnd()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!.getParentEdge()!);
            this.ctx.getRays().add(firstRef);
            this.ctx.getRays().add(secondRef);
            aroundA.removeElement(firstRef);
            aroundA.removeElement(secondRef);
            aroundB.removeElement(firstRef);
            aroundB.removeElement(secondRef);
            this.ctx
                .getInsideByVertex()
                .set(
                    centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                    firstRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                );
            this.ctx
                .getInsideByVertex()
                .set(
                    centerRef[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
                    firstBRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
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
            /// BORROW: element of `aroundA`; valid in this function
            let firstRef: _SetOperationCurveRay = aroundA.get(i);
            /// BORROW: element of `aroundA`; valid in this function
            let secondRef: _SetOperationCurveRay = aroundA.get((i + 1) % n);
            let j = aroundB.indexOf(firstRef);
            for (order = 1; order >= -1; order -= 2) {
                if (aroundB.get((j + order + n) % n) !== secondRef) {
                    continue;
                }
                // Better when the result takes one of the two parts
                // between the rays: the null edge then joins that part to
                // the rest, and the vertex of the result stays one.
                let keptA = this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.A,
                    firstRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.A]!,
                );
                let keptB = this.keeps(
                    _PolyhedralBoundedSolidSetNeighborhoodClassifier.B,
                    order === 1
                        ? firstRef.getInsideAfter()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!
                        : firstRef.getInsideBefore()[_PolyhedralBoundedSolidSetNeighborhoodClassifier.B]!,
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
                "Boolean operation: the intersection curve crosses itself " + "at " + aroundA.get(0).getPosition(),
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
    /// BORROW: `contactRef`: valid during the call
    private static tokensAround(contactRef: _Contact, solid: number): ArrayList<_Token> {
        /// BORROW: element of `contactRef.getSide()`; valid in this function
        let sideRef: _SetOperationNeighborhood = contactRef.getSide()[solid]!;
        let rays: ArrayList<_SetOperationCurveRay> = contactRef.getAround().get(solid);
        let tokens: ArrayList<_Token> = new ArrayList<_Token>();
        let next = 0;
        let i: number;

        for (i = 0; i < sideRef.numberOfSectors(); i++) {
            while (
                next < rays.size() &&
                rays.get(next).getPlace()[solid] === i &&
                !rays.get(next).getAlongSpoke()[solid]
            ) {
                tokens.add(new _Token(null, rays.get(next)));
                next++;
            }
            /// BORROW: element of `rays`; valid in this function
            let alongRef: _SetOperationCurveRay | null =
                next < rays.size() && rays.get(next).getPlace()[solid] === i ? rays.get(next) : null;
            if (alongRef !== null) {
                next++;
                if (!alongRef.getInsideBefore()[solid]) {
                    tokens.add(new _Token(null, alongRef));
                }
            }
            if (sideRef.getFace() === null) {
                tokens.add(new _Token(sideRef.getSpokes().get(i), null));
            }
            if (alongRef !== null && alongRef.getInsideBefore()[solid]) {
                tokens.add(new _Token(null, alongRef));
            }
        }
        return tokens;
    }

    private nextVertexId(solid: number): number {
        return _PolyhedralBoundedSolidIdNamespace.nextVertexId(
            this.solidsRef[solid]!,
            this.solidsRef[1 - solid]!,
            _PolyhedralBoundedSolidOperator.idNamespaceRef,
        );
    }

    /**
    Adds a vertex inside a face, as a ring of its own, and its only
    half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
    */
    /// BORROW: `sideRef`: valid during the call
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    private pointInsideFace(
        solid: number,
        sideRef: _SetOperationNeighborhood,
        tokens: ArrayList<_Token>,
    ): _PolyhedralBoundedSolidVertex {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.previous`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge = sideRef
            .getFace()!
            .getBoundariesList()
            .get(0)!
            .getBoundaryStartHalfEdge()!;

        PolyhedralBoundedSolidEulerOperators.lmev(
            this.solidsRef[solid]!,
            heRef,
            heRef,
            this.nextVertexId(solid),
            sideRef.getPosition(),
        );
        heRef = heRef.previous()!;
        PolyhedralBoundedSolidEulerOperators.lkemr(this.solidsRef[solid]!, heRef.mirrorHalfEdge(), heRef);
        tokens.add(new _Token(heRef, null));
        return heRef.getStartingVertex();
    }

    /// BORROW: `rayRef`: valid during the call
    private static indexOf(tokens: ArrayList<_Token>, rayRef: _SetOperationCurveRay): number {
        let i: number;

        for (i = 0; i < tokens.size(); i++) {
            if (tokens.get(i).getRay() === rayRef) {
                return i;
            }
        }
        return -1;
    }

    /**
    Separates with a null edge what is between the rays `firstRef` and
    `secondRef` around a vertex from the rest, and replaces it in `tokens` by
    the null edge. No other ray is between them.
    @return the vertex that stays with the rest
    */
    /// BORROW: `firstRef`, `secondRef`, `centerRef`: valid during the call
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid
    private separate(
        solid: number,
        tokens: ArrayList<_Token>,
        firstRef: _SetOperationCurveRay,
        secondRef: _SetOperationCurveRay,
        centerRef: _PolyhedralBoundedSolidVertex,
    ): _PolyhedralBoundedSolidVertex {
        let rest: ArrayList<_Token> = new ArrayList<_Token>();
        /// BORROW: result of `_Token.getHalfEdge`; valid in this function
        let firstInsideRef: _PolyhedralBoundedSolidHalfEdge | null = null;
        /// BORROW: result of `_Token.getHalfEdge`; valid in this function
        let firstOutsideRef: _PolyhedralBoundedSolidHalfEdge | null = null;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.previous`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this function
        let toRestRef: _PolyhedralBoundedSolidHalfEdge;
        let n = tokens.size();
        let start = _PolyhedralBoundedSolidSetNeighborhoodClassifier.indexOf(tokens, firstRef);
        let between = true;
        let i: number;

        for (i = 1; i < n; i++) {
            let token: _Token = tokens.get((start + i) % n);
            if (token.getRay() === secondRef) {
                between = false;
                continue;
            }
            if (between) {
                if (firstInsideRef === null) {
                    firstInsideRef = token.getHalfEdge();
                }
                continue;
            }
            if (firstOutsideRef === null) {
                firstOutsideRef = token.getHalfEdge();
            }
            rest.add(token);
        }

        let isStrut = firstInsideRef === null || firstOutsideRef === null;
        /// BORROW: `firstInsideRef`, `firstOutsideRef`; valid in this function
        let fromRef: _PolyhedralBoundedSolidHalfEdge = firstInsideRef !== null ? firstInsideRef : firstOutsideRef!;
        /// BORROW: `firstOutsideRef`, `firstInsideRef`; valid in this function
        let toRef: _PolyhedralBoundedSolidHalfEdge = firstOutsideRef !== null ? firstOutsideRef : firstInsideRef!;
        PolyhedralBoundedSolidEulerOperators.lmev(
            this.solidsRef[solid]!,
            fromRef,
            toRef,
            this.nextVertexId(solid),
            centerRef.getPosition(),
        );
        toRestRef = toRef.previous()!;

        // `toRestRef` starts at the new vertex. The new vertex takes what is
        // between the rays, except when that is everything the vertex had:
        // then the new one stays alone with the rest.
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`, `toRestRef`; valid in this function
        let fromRestRef: _PolyhedralBoundedSolidHalfEdge = toRestRef.mirrorHalfEdge()!;
        if (isStrut && firstInsideRef !== null) {
            fromRestRef = toRestRef;
            toRestRef = fromRestRef.mirrorHalfEdge()!;
        }
        firstRef.getEnd()[solid] = fromRestRef;
        secondRef.getEnd()[solid] = toRestRef;
        this.ctx.getInsideByVertex().set(toRestRef.getStartingVertex(), firstRef.getInsideAfter()[solid]!);
        tokens.clear();
        tokens.add(new _Token(fromRestRef, null));
        for (i = 0; i < rest.size(); i++) {
            // A vertex without edges gives its half-edge to the null edge
            if (rest.get(i).getHalfEdge() !== fromRestRef) {
                tokens.add(rest.get(i));
            }
        }
        return fromRestRef.getStartingVertex();
    }
}

/** A contact point: its neighborhoods and the rays around each one. */
class _Contact {
    /// OWN: built in `buildNeighborhoods`; elements released with the contact
    private readonly side: (_SetOperationNeighborhood | null)[] = new Array<_SetOperationNeighborhood | null>(2).fill(
        null,
    );
    /// ARENA: vertex of an operand solid, null when it is on a face; released with that solid
    private readonly vertexRef: (_PolyhedralBoundedSolidVertex | null)[] =
        new Array<_PolyhedralBoundedSolidVertex | null>(2).fill(null);
    /// ARENA: face of an operand solid, null for two vertices; released with that solid
    private faceRef: _PolyhedralBoundedSolidFace | null = null;
    /// ARENA: ray of the set operation; released with the context
    private readonly around: ArrayList<ArrayList<_SetOperationCurveRay>> = new ArrayList<
        ArrayList<_SetOperationCurveRay>
    >();

    /** Faces of A, and the face of B on the same plane for each one. */
    /// ARENA: faces of an operand solid; released with that solid
    private readonly coplanarOfA: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();
    /// ARENA: faces of an operand solid; released with that solid
    private readonly coplanarOfB: ArrayList<_PolyhedralBoundedSolidFace> = new ArrayList<_PolyhedralBoundedSolidFace>();

    public constructor() {
        this.around.add(new ArrayList<_SetOperationCurveRay>());
        this.around.add(new ArrayList<_SetOperationCurveRay>());
    }

    public getSide(): (_SetOperationNeighborhood | null)[] {
        return this.side;
    }

    public getVertex(): (_PolyhedralBoundedSolidVertex | null)[] {
        return this.vertexRef;
    }

    /// ARENA: `valueRef`: kept in attribute `faceRef`
    public setFace(valueRef: _PolyhedralBoundedSolidFace | null): void {
        this.faceRef = valueRef;
    }

    public getAround(): ArrayList<ArrayList<_SetOperationCurveRay>> {
        return this.around;
    }

    public getCoplanarOfA(): ArrayList<_PolyhedralBoundedSolidFace> {
        return this.coplanarOfA;
    }

    public getCoplanarOfB(): ArrayList<_PolyhedralBoundedSolidFace> {
        return this.coplanarOfB;
    }

    /// ARENA: `faceOfARef`, `faceOfBRef`: face of the solid's `polygonsList`; released with the solid
    public addCoplanarFaces(faceOfARef: _PolyhedralBoundedSolidFace, faceOfBRef: _PolyhedralBoundedSolidFace): void {
        this.coplanarOfA.add(faceOfARef);
        this.coplanarOfB.add(faceOfBRef);
    }

    public buildNeighborhoods(normals: Map<_PolyhedralBoundedSolidFace, Vector3Dd>): void {
        let k: number;

        for (k = 0; k < 2; k++) {
            this.side[k] =
                this.vertexRef[k] !== null
                    ? new _SetOperationNeighborhood(this.vertexRef[k]!, normals)
                    : new _SetOperationNeighborhood(this.faceRef!, normals, this.vertexRef[1 - k]!.getPosition());
        }
    }
}

/**
What is found walking around a vertex while null edges are inserted:
a half-edge that starts at it, or a ray in one of its corners.
*/
class _Token {
    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid
    private readonly halfEdgeRef: _PolyhedralBoundedSolidHalfEdge | null;
    /// ARENA: ray of the set operation; released with the context
    private readonly rayRef: _SetOperationCurveRay | null;

    /// ARENA: `halfEdgeRef`: half-edge of the `halfEdgesList` of its loop; released with the solid
    /// ARENA: `rayRef`: ray of the set operation; released with the context
    public constructor(halfEdgeRef: _PolyhedralBoundedSolidHalfEdge | null, rayRef: _SetOperationCurveRay | null) {
        this.halfEdgeRef = halfEdgeRef;
        this.rayRef = rayRef;
    }

    /// ARENA (return): attribute `halfEdgeRef`
    public getHalfEdge(): _PolyhedralBoundedSolidHalfEdge | null {
        return this.halfEdgeRef;
    }

    /// ARENA (return): attribute `rayRef`
    public getRay(): _SetOperationCurveRay | null {
        return this.rayRef;
    }
}
