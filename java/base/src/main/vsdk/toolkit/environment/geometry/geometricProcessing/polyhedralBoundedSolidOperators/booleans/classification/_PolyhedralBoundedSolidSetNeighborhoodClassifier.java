//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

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
final class _PolyhedralBoundedSolidSetNeighborhoodClassifier
    extends _PolyhedralBoundedSolidOperator
{
    private static final int A = _SetOperationCurveRay.A;
    private static final int B = _SetOperationCurveRay.B;

    private static final int OUT = 0;
    private static final int IN = 1;
    private static final int ON_SAME = 2;
    private static final int ON_OPPOSITE = 3;

    /** Sine under which two planes are told apart by their contacts. */
    private static final double NEARLY_PARALLEL = 0.1;

    /** Difference with a half turn under which a sector is straight. */
    private static final double STRAIGHT = 1.0e-3;

    /** A contact point: its neighborhoods and the rays around each one. */
    private static final class _Contact
    {
        /// OWN: built in `buildNeighborhoods`; elements released with the contact.
        private final _SetOperationNeighborhood[] side =
            new _SetOperationNeighborhood[2];
        /// ARENA: vertex of an operand solid, null when it is on a face; released with that solid.
        private final _PolyhedralBoundedSolidVertex[] vertexRef =
            new _PolyhedralBoundedSolidVertex[2];
        /// ARENA: face of an operand solid, null for two vertices; released with that solid.
        private _PolyhedralBoundedSolidFace faceRef;
        /// ARENA: ray of `_SetOperationContext.rays`; released with the context.
        private final ArrayList<ArrayList<_SetOperationCurveRay>> around =
            new ArrayList<ArrayList<_SetOperationCurveRay>>();

        /** Faces of A, and the face of B on the same plane for each one. */
        /// ARENA: faces of an operand solid; released with that solid.
        private final ArrayList<_PolyhedralBoundedSolidFace> coplanarOfA =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        /// ARENA: faces of an operand solid; released with that solid.
        private final ArrayList<_PolyhedralBoundedSolidFace> coplanarOfB =
            new ArrayList<_PolyhedralBoundedSolidFace>();

        _Contact()
        {
            around.add(new ArrayList<_SetOperationCurveRay>());
            around.add(new ArrayList<_SetOperationCurveRay>());
        }

        /// ARENA: `faceOfARef`, `faceOfBRef`: face of the solid's `polygonsList`; released with the
        /// solid.
        void addCoplanarFaces(_PolyhedralBoundedSolidFace faceOfARef,
            _PolyhedralBoundedSolidFace faceOfBRef)
        {
            coplanarOfA.add(faceOfARef);
            coplanarOfB.add(faceOfBRef);
        }

        void buildNeighborhoods(
            IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd> normals)
        {
            int k;

            for ( k = 0; k < 2; k++ ) {
                side[k] = vertexRef[k] != null ?
                    new _SetOperationNeighborhood(vertexRef[k], normals) :
                    new _SetOperationNeighborhood(faceRef,
                        vertexRef[1 - k].getPosition(), normals);
            }
        }

        _SetOperationNeighborhood[] getSide()
        {
            return side;
        }

        _PolyhedralBoundedSolidVertex[] getVertex()
        {
            return vertexRef;
        }

        /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
        void setFace(_PolyhedralBoundedSolidFace faceRef)
        {
            this.faceRef = faceRef;
        }

        ArrayList<ArrayList<_SetOperationCurveRay>> getAround()
        {
            return around;
        }

        ArrayList<_PolyhedralBoundedSolidFace> getCoplanarOfA()
        {
            return coplanarOfA;
        }

        ArrayList<_PolyhedralBoundedSolidFace> getCoplanarOfB()
        {
            return coplanarOfB;
        }
    }

    /**
    What is found walking around a vertex while null edges are inserted:
    a half-edge that starts at it, or a ray in one of its corners.
    */
    private static final class _Token
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        private final _PolyhedralBoundedSolidHalfEdge halfEdgeRef;
        /// ARENA: ray of `_SetOperationContext.rays`; released with the context.
        private final _SetOperationCurveRay rayRef;

        /// ARENA: `halfEdgeRef`: half-edge of the `halfEdgesList` of its loop; released with the
        /// solid.
        /// ARENA: `rayRef`: ray of `_SetOperationContext.rays`; released with the context.
        _Token(_PolyhedralBoundedSolidHalfEdge halfEdgeRef,
            _SetOperationCurveRay rayRef)
        {
            this.halfEdgeRef = halfEdgeRef;
            this.rayRef = rayRef;
        }

        /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge getHalfEdge()
        {
            return halfEdgeRef;
        }

        /// BORROW (return): attribute `rayRef`.
        _SetOperationCurveRay getRay()
        {
            return rayRef;
        }
    }

    private final int operation;
    /// BORROW: operand solid of the caller, edited in place.
    private final PolyhedralBoundedSolid[] solidsRef;
    private final _SetOperationContext ctx;
    private final IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd>
        faceNormals =
            new IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd>();

    /** Vertex or face of the other solid that each vertex touches. */
    /// ARENA: vertices of an operand solid; released with that solid.
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex> vertexContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidVertex>();
    /// ARENA: faces of an operand solid; released with that solid.
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace> faceContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidFace>();

    /// ARENA: contact made by this classification; released with it.
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex, _Contact>
        contactOf =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex, _Contact>();

    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place.
    private _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
        PolyhedralBoundedSolid solidARef, PolyhedralBoundedSolid solidBRef,
        _SetOperationContext ctx)
    {
        operation = op;
        this.solidsRef = new PolyhedralBoundedSolid[] { solidARef, solidBRef };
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
    /// BORROW: `solidARef`, `solidBRef`: operand solid of the caller, edited in place.
    static void classify(int op, PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef, _SetOperationContext ctx)
    {
        _PolyhedralBoundedSolidSetNeighborhoodClassifier classifier =
            new _PolyhedralBoundedSolidSetNeighborhoodClassifier(op, solidARef,
                solidBRef, ctx);
        ArrayList<_Contact> contacts = classifier.contacts();
        int i;

        // Every contact is classified before the first null edge goes in:
        // null edges change what the half-edges around a vertex reach.
        for ( i = 0; i < contacts.size(); i++ ) {
            classifier.findRays(contacts.get(i));
        }
        for ( i = 0; i < contacts.size(); i++ ) {
            classifier.insertNullEdges(contacts.get(i));
        }
    }

    private ArrayList<_Contact> contacts()
    {
        ArrayList<_Contact> contacts = new ArrayList<_Contact>();
        int i;

        for ( i = 0; i < ctx.getSonvv().size(); i++ ) {
            _PolyhedralBoundedSolidSetOperatorVertexVertex found =
                ctx.getSonvv().get(i);
            if ( !isFree(found.getVa()) || !isFree(found.getVb()) ) {
                continue;
            }
            vertexContacts.put(found.getVa(), found.getVb());
            vertexContacts.put(found.getVb(), found.getVa());
            /// OWN: handed to list `contacts`.
            _Contact contact = new _Contact();
            contact.getVertex()[A] = found.getVa();
            contact.getVertex()[B] = found.getVb();
            contacts.add(contact);
        }
        for ( i = 0; i < ctx.getSonva().size(); i++ ) {
            addVertexOnFace(ctx.getSonva().get(i), A, contacts);
        }
        for ( i = 0; i < ctx.getSonvb().size(); i++ ) {
            addVertexOnFace(ctx.getSonvb().get(i), B, contacts);
        }
        for ( i = 0; i < contacts.size(); i++ ) {
            /// BORROW: element of `contacts`; valid in this method.
            _Contact contactRef = contacts.get(i);
            contactRef.buildNeighborhoods(faceNormals);
            contactOf.put(contactRef.getVertex()[A], contactRef);
            contactOf.put(contactRef.getVertex()[B], contactRef);
        }
        contactOf.remove(null);
        for ( i = 0; i < contacts.size(); i++ ) {
            findCoplanarFaces(contacts.get(i));
        }
        return contacts;
    }

    /**
    A vertex touches the other solid at one element. Inside the tolerance
    band generate can report a second one, next to the first.
    */
    /// BORROW: `vRef`: valid during the call.
    private boolean isFree(_PolyhedralBoundedSolidVertex vRef)
    {
        return !vertexContacts.containsKey(vRef) && !faceContacts.containsKey(vRef);
    }

    private void addVertexOnFace(
        _PolyhedralBoundedSolidSetOperatorVertexFace found, int solidOfVertex,
        ArrayList<_Contact> contacts)
    {
        if ( !isFree(found.getV()) ) {
            return;
        }
        faceContacts.put(found.getV(), found.getF());
        /// OWN: handed to list `contacts`.
        _Contact contact = new _Contact();
        contact.getVertex()[solidOfVertex] = found.getV();
        contact.setFace(found.getF());
        contacts.add(contact);
    }

    /** True when generate found the vertex in contact with the face. */
    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid.
    /// BORROW: `faceRef`: valid during the call.
    private boolean touches(_PolyhedralBoundedSolidVertex vRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex otherRef = vertexContacts.get(vRef);

        if ( otherRef == null ) {
            return faceContacts.get(vRef) == faceRef;
        }
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef = otherRef.getEmanatingHalfEdge();
        do {
            if ( heRef.getParentLoop().getParentFace() == faceRef ) {
                return true;
            }
            heRef = heRef.mirrorHalfEdge().next();
        } while ( heRef != otherRef.getEmanatingHalfEdge() );
        return false;
    }

    //= Relative position of two sectors ===================================

    /**
    Finds the pairs of faces that lie on one plane where they overlap around
    a contact. The overlap is a polygon, and the two faces are on one plane
    there when all its corners are contacts. Away from it the faces can be
    apart, when there is a small angle between them.
    */
    /// ARENA: `contactRef`: contact made by this classification; released with it.
    private void findCoplanarFaces(_Contact contactRef)
    {
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood aRef = contactRef.getSide()[A];
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood bRef = contactRef.getSide()[B];
        int i;
        int j;
        int k;

        for ( i = 0; i < aRef.numberOfSectors(); i++ ) {
            for ( j = 0; j < bRef.numberOfSectors(); j++ ) {
                /// ARENA: face of the solid's `polygonsList`; released with the solid.
                _PolyhedralBoundedSolidFace faceOfARef = aRef.faceOfSector(i);
                /// ARENA: face of the solid's `polygonsList`; released with the solid.
                _PolyhedralBoundedSolidFace faceOfBRef = bRef.faceOfSector(j);
                double sine = aRef.getNormals().get(i).crossProduct(bRef.getNormals().get(j))
                    .length();
                if ( areCoplanar(contactRef, faceOfARef, faceOfBRef) ||
                     sine >= NEARLY_PARALLEL ) {
                    continue;
                }
                if ( sine <= ctx.getReachFactor() *
                         numericContext.unitVectorTolerance() ) {
                    contactRef.addCoplanarFaces(faceOfARef, faceOfBRef);
                }
                else if ( haveDifferentDirections(
                              sharedSpokes(contactRef, faceOfARef, faceOfBRef)) ) {
                    ArrayList<_Contact> corners = cornersOfOverlap(contactRef,
                        faceOfARef, faceOfBRef);
                    for ( k = 0; corners != null && k < corners.size();
                          k++ ) {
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
    /// ARENA: `firstRef`: contact made by this classification; released with it.
    /// BORROW: `faceOfARef`, `faceOfBRef`: valid during the call.
    private ArrayList<_Contact> cornersOfOverlap(_Contact firstRef,
        _PolyhedralBoundedSolidFace faceOfARef,
        _PolyhedralBoundedSolidFace faceOfBRef)
    {
        ArrayList<_Contact> corners = new ArrayList<_Contact>();
        int i;
        int j;

        corners.add(firstRef);
        for ( i = 0; i < corners.size(); i++ ) {
            ArrayList<_PolyhedralBoundedSolidHalfEdge> shared =
                sharedSpokes(corners.get(i), faceOfARef, faceOfBRef);
            /// BORROW: `nextRef`; valid in this method.
            _Contact neighborRef = null;
            boolean hasTwo = false;
            for ( j = 0; j < shared.size(); j++ ) {
                /// BORROW: element of `contactOf`; valid in this method.
                _Contact nextRef = contactOf.get(
                    shared.get(j).next().getStartingVertex());
                hasTwo = hasTwo || neighborRef != null && nextRef != neighborRef;
                neighborRef = nextRef;
                if ( !corners.contains(nextRef) ) {
                    corners.add(nextRef);
                }
            }
            if ( !hasTwo ) {
                return null;
            }
        }
        return corners;
    }

    private boolean haveDifferentDirections(
        ArrayList<_PolyhedralBoundedSolidHalfEdge> spokes)
    {
        int i;
        int j;

        for ( i = 0; i < spokes.size(); i++ ) {
            for ( j = 0; j < i; j++ ) {
                Vector3Dd u = _SetOperationNeighborhood.vectorOf(
                    spokes.get(i));
                Vector3Dd v = _SetOperationNeighborhood.vectorOf(
                    spokes.get(j));
                if ( u.crossProduct(v).length() > 2.0 *
                         _PolyhedralBoundedSolidSetIntersector.reach(
                             ctx.getReachFactor()) *
                         Math.max(u.length(), v.length()) ) {
                    return true;
                }
            }
        }
        return false;
    }

    /** Spokes of either face that go along both faces. */
    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call.
    private ArrayList<_PolyhedralBoundedSolidHalfEdge> sharedSpokes(
        _Contact contactRef, _PolyhedralBoundedSolidFace faceOfARef,
        _PolyhedralBoundedSolidFace faceOfBRef)
    {
        ArrayList<_PolyhedralBoundedSolidHalfEdge> shared =
            new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

        addSharedSpokes(contactRef.getSide()[A], faceOfARef, faceOfBRef, shared);
        addSharedSpokes(contactRef.getSide()[B], faceOfBRef, faceOfARef, shared);
        return shared;
    }

    /// BORROW: `sideRef`, `ownRef`, `otherRef`: valid during the call.
    private void addSharedSpokes(_SetOperationNeighborhood sideRef,
        _PolyhedralBoundedSolidFace ownRef, _PolyhedralBoundedSolidFace otherRef,
        ArrayList<_PolyhedralBoundedSolidHalfEdge> shared)
    {
        int i;

        for ( i = 0; i < sideRef.getSpokes().size(); i++ ) {
            if ( (sideRef.faceOfSector(i) == ownRef ||
                  sideRef.faceOfSector(sideRef.nextSector(i)) == ownRef) &&
                 touches(sideRef.spokeEnd(i), otherRef) ) {
                shared.add(sideRef.getSpokes().get(i));
            }
        }
    }

    /// BORROW: `contactRef`, `faceOfARef`, `faceOfBRef`: valid during the call.
    private static boolean areCoplanar(_Contact contactRef,
        _PolyhedralBoundedSolidFace faceOfARef,
        _PolyhedralBoundedSolidFace faceOfBRef)
    {
        int i;

        for ( i = 0; i < contactRef.getCoplanarOfA().size(); i++ ) {
            if ( contactRef.getCoplanarOfA().get(i) == faceOfARef &&
                 contactRef.getCoplanarOfB().get(i) == faceOfBRef ) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `contactRef`: valid during the call.
    private static boolean areCoplanar(_Contact contactRef, int solid,
        int sector, int otherSector)
    {
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace ownRef =
            contactRef.getSide()[solid].faceOfSector(sector);
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace otherRef =
            contactRef.getSide()[1 - solid].faceOfSector(otherSector);

        return solid == A ? areCoplanar(contactRef, ownRef, otherRef) :
            areCoplanar(contactRef, otherRef, ownRef);
    }

    /**
    Side of the plane of a sector on which a spoke of the other solid goes:
    1 outwards, -1 inwards, 0 along it. What generate found in contact with
    the face goes along it.
    */
    /// BORROW: `ownRef`, `otherRef`: valid during the call.
    private int sideOfSpoke(_SetOperationNeighborhood ownRef, int spoke,
        _SetOperationNeighborhood otherRef, int otherSector)
    {
        if ( touches(ownRef.spokeEnd(spoke), otherRef.faceOfSector(otherSector)) ) {
            return 0;
        }
        return (int)Math.signum(ownRef.getSpokeVectors().get(spoke).dotProduct(
            otherRef.getNormals().get(otherSector)));
    }

    //= Rays of the curve ==================================================

    /// BORROW: `contactRef`: valid during the call.
    private void findRays(_Contact contactRef)
    {
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood aRef = contactRef.getSide()[A];
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood bRef = contactRef.getSide()[B];
        ArrayList<_SetOperationCurveRay> meetings =
            new ArrayList<_SetOperationCurveRay>();
        int i;
        int j;

        for ( i = 0; i < aRef.getSpokes().size(); i++ ) {
            j = spokeAlong(aRef, i, bRef);
            if ( j >= 0 ) {
                meetings.add(meeting(contactRef, aRef.getSpokeVectors().get(i), i, true,
                    j, true));
                continue;
            }
            j = sectorAlong(aRef, i, bRef);
            if ( j >= 0 ) {
                meetings.add(meeting(contactRef, aRef.getSpokeVectors().get(i), i, true,
                    j, false));
            }
        }
        for ( j = 0; j < bRef.getSpokes().size(); j++ ) {
            if ( spokeAlong(bRef, j, aRef) < 0 ) {
                i = sectorAlong(bRef, j, aRef);
                if ( i >= 0 ) {
                    meetings.add(meeting(contactRef, bRef.getSpokeVectors().get(j), i,
                        false, j, true));
                }
            }
        }
        for ( i = 0; i < aRef.numberOfSectors(); i++ ) {
            for ( j = 0; j < bRef.numberOfSectors(); j++ ) {
                addCrossing(contactRef, i, j, 1, meetings);
                addCrossing(contactRef, i, j, -1, meetings);
            }
        }

        for ( i = 0; i < meetings.size(); i++ ) {
            /// BORROW: element of `meetings`; valid in this method.
            _SetOperationCurveRay rayRef = meetings.get(i);
            boolean crossesA = rayRef.getInsideBefore()[A] != rayRef.getInsideAfter()[A];
            boolean crossesB = rayRef.getInsideBefore()[B] != rayRef.getInsideAfter()[B];
            if ( crossesA != crossesB ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two solids disagree about the " +
                    "intersection curve at " + rayRef.getPosition());
            }
            if ( crossesA ) {
                contactRef.getAround().get(A).add(rayRef);
                contactRef.getAround().get(B).add(rayRef);
            }
            else if ( isKept(A, rayRef.getInsideBefore()[A]) &&
                      isKept(B, rayRef.getInsideBefore()[B]) ) {
                throw touching(rayRef.getPosition(), "along an edge");
            }
        }
        sortAround(contactRef, A);
        sortAround(contactRef, B);
        if ( contactRef.getAround().get(A).isEmpty() ) {
            checkIsolatedContact(contactRef, meetings);
        }
        else {
            checkSingleNeighborhood(contactRef);
        }
    }

    /** Spoke of `otherRef` with the same two ends as that of `ownRef`, or -1. */
    /// BORROW: `ownRef`, `otherRef`: valid during the call.
    private int spokeAlong(_SetOperationNeighborhood ownRef, int spoke,
        _SetOperationNeighborhood otherRef)
    {
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex endRef =
            vertexContacts.get(ownRef.spokeEnd(spoke));
        int i;

        for ( i = 0; endRef != null && i < otherRef.getSpokes().size(); i++ ) {
            if ( otherRef.spokeEnd(i) == endRef ) {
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
    /// BORROW: `ownRef`, `otherRef`: valid during the call.
    private int sectorAlong(_SetOperationNeighborhood ownRef, int spoke,
        _SetOperationNeighborhood otherRef)
    {
        Vector3Dd vector = ownRef.getSpokeVectors().get(spoke);
        double best = Double.MAX_VALUE;
        int found = -1;
        int i;

        for ( i = 0; i < otherRef.numberOfSectors(); i++ ) {
            double distance = Math.abs(vector.dotProduct(
                otherRef.getNormals().get(i)));
            if ( distance < best &&
                 touches(ownRef.spokeEnd(spoke), otherRef.faceOfSector(i)) &&
                 otherRef.sectorContains(i, vector) ) {
                best = distance;
                found = i;
            }
        }
        return found;
    }

    /// BORROW: `contactRef`: valid during the call.
    /// ARENA (return): ray of `_SetOperationContext.rays`; released with the context.
    private _SetOperationCurveRay meeting(_Contact contactRef, Vector3Dd vector,
        int placeA, boolean alongSpokeA, int placeB, boolean alongSpokeB)
    {
        /// OWN: returned to the caller.
        _SetOperationCurveRay ray = new _SetOperationCurveRay(
            contactRef.getSide()[A].getPosition(), new Vector3Dd(vector).normalized());
        int k;

        ray.getPlace()[A] = placeA;
        ray.getPlace()[B] = placeB;
        ray.getAlongSpoke()[A] = alongSpokeA;
        ray.getAlongSpoke()[B] = alongSpokeB;
        for ( k = 0; k < 2; k++ ) {
            if ( !ray.getAlongSpoke()[k] ) {
                ray.getAngle()[k] = contactRef.getSide()[k].angleInSector(ray.getPlace()[k],
                    ray.getDirection());
                ray.getFace()[k] = contactRef.getSide()[k].faceOfSector(ray.getPlace()[k]);
            }
        }
        if ( alongSpokeA ) {
            nameEdge(ray, _SetOperationCurveRay.ALONG_EDGE_OF_A,
                contactRef.getSide()[A].getSpokes().get(placeA));
        }
        else if ( alongSpokeB ) {
            nameEdge(ray, _SetOperationCurveRay.ALONG_EDGE_OF_B,
                contactRef.getSide()[B].getSpokes().get(placeB));
        }
        else {
            ray.setSegmentKind(_SetOperationCurveRay.ACROSS_TWO_FACES);
            ray.setSegmentId1(ray.getFace()[A].getId());
            ray.setSegmentId2(ray.getFace()[B].getId());
        }
        if ( alongSpokeA || alongSpokeB ) {
            classifySides(contactRef, ray);
        }
        return ray;
    }

    /// BORROW: `rayRef`, `heRef`: valid during the call.
    private static void nameEdge(_SetOperationCurveRay rayRef, int kind,
        _PolyhedralBoundedSolidHalfEdge heRef)
    {
        int first = heRef.getStartingVertex().getId();
        int second = heRef.next().getStartingVertex().getId();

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
    /// BORROW: `contactRef`: valid during the call.
    private void addCrossing(_Contact contactRef, int i, int j, int sign,
        ArrayList<_SetOperationCurveRay> meetings)
    {
        if ( areCoplanar(contactRef, A, i, j) ||
             !crosses(contactRef, A, i, j, sign) ||
             !crosses(contactRef, B, j, i, -sign) ) {
            return;
        }
        /// ARENA: ray of `_SetOperationContext.rays`; released with the context.
        _SetOperationCurveRay rayRef = meeting(contactRef,
            contactRef.getSide()[A].getNormals().get(i).crossProduct(
                contactRef.getSide()[B].getNormals().get(j)).multiply(sign), i, false, j,
            false);
        rayRef.getInsideBefore()[A] = sign > 0;
        rayRef.getInsideAfter()[A] = sign < 0;
        rayRef.getInsideBefore()[B] = sign < 0;
        rayRef.getInsideAfter()[B] = sign > 0;
        meetings.add(rayRef);
    }

    /**
    True when the sector of `solid` contains the direction `sign` times its
    normal by the one of the sector of the other solid.
    */
    /// BORROW: `contactRef`: valid during the call.
    private boolean crosses(_Contact contactRef, int solid, int sector,
        int otherSector, int sign)
    {
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood ownRef = contactRef.getSide()[solid];
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood otherRef = contactRef.getSide()[1 - solid];

        if ( ownRef.getFace() != null ) {
            return true;
        }
        boolean afterOwnSpoke = sign * sideOfSpoke(ownRef, sector, otherRef,
            otherSector) > 0;
        boolean beforePreviousSpoke = sign * sideOfSpoke(ownRef,
            ownRef.previousSpoke(sector), otherRef, otherSector) < 0;
        return ownRef.angleOfSector(sector) > Math.PI + STRAIGHT ?
            afterOwnSpoke || beforePreviousSpoke :
            afterOwnSpoke && beforePreviousSpoke;
    }

    //= Section perpendicular to a ray =====================================

    /**
    Classifies the surface of both solids next to a ray along an edge. In
    the section perpendicular to the ray the surface of each solid is two
    half-planes, in walking order: the solid goes counterclockwise from the
    second one to the first one. Only their order around the ray matters.
    */
    /// BORROW: `contactRef`, `rayRef`: valid during the call.
    private void classifySides(_Contact contactRef, _SetOperationCurveRay rayRef)
    {
        Vector3Dd axis = null;
        double[][] angle = new double[2][2];
        int[][] coplanarWith = { { -1, -1 }, { -1, -1 } };
        int k;
        int h;
        int g;

        for ( k = 0; k < 2; k++ ) {
            for ( h = 0; h < 2; h++ ) {
                Vector3Dd halfPlane = halfPlane(contactRef.getSide()[k], rayRef, k, h);
                if ( axis == null ) {
                    axis = halfPlane;
                }
                angle[k][h] = turn(axis, halfPlane, rayRef.getDirection());
            }
        }
        for ( h = 0; h < 2; h++ ) {
            for ( g = 0; g < 2; g++ ) {
                int i = sectorOf(contactRef.getSide()[A], rayRef, A, h);
                int j = sectorOf(contactRef.getSide()[B], rayRef, B, g);
                boolean isSame = contactRef.getSide()[A].getNormals().get(i).dotProduct(
                    contactRef.getSide()[B].getNormals().get(j)) > 0.0;
                double difference = wrapped(angle[A][h] - angle[B][g]);
                if ( Math.abs(difference) > NEARLY_PARALLEL ) {
                    continue;
                }
                if ( areCoplanar(contactRef, A, i, j) ) {
                    angle[A][h] = angle[B][g];
                    coplanarWith[A][h] = isSame ? ON_SAME : ON_OPPOSITE;
                    coplanarWith[B][g] = coplanarWith[A][h];
                    continue;
                }
                // Outwards of B is counterclockwise of its first half-plane
                // and clockwise of the second one
                int side = sideOfHalfPlane(contactRef, rayRef, h, i, j);
                if ( (g == 0 ? side : -side) * difference < 0.0 ) {
                    angle[A][h] = angle[B][g] - difference;
                }
            }
        }
        for ( k = 0; k < 2; k++ ) {
            rayRef.getInsideBefore()[k] = countsAsInside(k, stateOf(angle,
                coplanarWith, k, 0), operation);
            rayRef.getInsideAfter()[k] = countsAsInside(k, stateOf(angle,
                coplanarWith, k, 1), operation);
        }
    }

    /// BORROW: `angleRef`, `coplanarWithRef`: valid during the call.
    private static int stateOf(double[][] angleRef, int[][] coplanarWithRef,
        int solid, int which)
    {
        double[] other = angleRef[1 - solid];

        if ( coplanarWithRef[solid][which] >= 0 ) {
            return coplanarWithRef[solid][which];
        }
        return positive(angleRef[solid][which] - other[1]) <
            positive(other[0] - other[1]) ? IN : OUT;
    }

    /// BORROW: `sideRef`, `rayRef`: valid during the call.
    private static int sectorOf(_SetOperationNeighborhood sideRef,
        _SetOperationCurveRay rayRef, int solid, int which)
    {
        return which == 1 && rayRef.getAlongSpoke()[solid] ?
            sideRef.nextSector(rayRef.getPlace()[solid]) : rayRef.getPlace()[solid];
    }

    /// BORROW: `sideRef`, `rayRef`: valid during the call.
    private static Vector3Dd halfPlane(_SetOperationNeighborhood sideRef,
        _SetOperationCurveRay rayRef, int solid, int which)
    {
        Vector3Dd normal = sideRef.getNormals().get(sectorOf(sideRef, rayRef, solid,
            which));

        return (which == 0 ? normal.crossProduct(rayRef.getDirection()) :
            rayRef.getDirection().crossProduct(normal)).normalized();
    }

    /**
    Side of the plane of sector `j` of B on which half-plane `which` of A
    lies, taken from the other spoke of its sector `i`; 0 when that spoke
    does not tell.
    */
    /// BORROW: `contactRef`, `rayRef`: valid during the call.
    private int sideOfHalfPlane(_Contact contactRef, _SetOperationCurveRay rayRef,
        int which, int i, int j)
    {
        /// BORROW: element of the `side` of the contact; valid in this method.
        _SetOperationNeighborhood aRef = contactRef.getSide()[A];

        if ( !rayRef.getAlongSpoke()[A] ) {
            return 0;
        }
        double angle = aRef.angleOfSector(i);
        if ( Math.abs(angle - Math.PI) < STRAIGHT ) {
            return 0;
        }
        int side = sideOfSpoke(aRef, which == 0 ? aRef.previousSpoke(i) : i,
            contactRef.getSide()[B], j);
        return angle < Math.PI ? side : -side;
    }

    private static double positive(double angle)
    {
        return angle < 0.0 ? angle + 2.0 * Math.PI : angle;
    }

    private static double wrapped(double angle)
    {
        if ( angle > Math.PI ) {
            return angle - 2.0 * Math.PI;
        }
        return angle <= -Math.PI ? angle + 2.0 * Math.PI : angle;
    }

    /** Counterclockwise angle about `axis` between two directions. */
    private static double turn(Vector3Dd from, Vector3Dd to, Vector3Dd axis)
    {
        return positive(Math.atan2(axis.crossProduct(from).dotProduct(to),
            from.dotProduct(to)));
    }

    /**
    Side on which a part of the surface of `solid` is counted. Surface on
    the surface of the other solid is counted so that the result has one
    copy of it when it belongs to the result and none otherwise
    ([MANT1988] Sec. 15.6.2, Program 15.10). This is the same as growing A a
    little for the union and shrinking it for the other operations.
    */
    static boolean countsAsInside(int solid, int state, int op)
    {
        if ( state == IN || state == OUT ) {
            return state == IN;
        }
        if ( op == UNION ) {
            return solid == B || state == ON_OPPOSITE;
        }
        return solid == A && state == ON_SAME;
    }

    /**
    {@link #countsAsInside} for surface on the surface of the other solid.
    */
    static boolean sharedSurfaceCountsAsInside(int solid,
        boolean sameOrientation, int op)
    {
        return countsAsInside(solid, sameOrientation ? ON_SAME : ON_OPPOSITE,
            op);
    }

    /** True when the result takes that part of the surface of `solid`. */
    static boolean isKept(int solid, boolean inside, int op)
    {
        return inside == (solid == A ? op == INTERSECTION : op != UNION);
    }

    private boolean isKept(int solid, boolean inside)
    {
        return isKept(solid, inside, operation);
    }

    //= Order of the rays around each neighborhood =========================

    /// BORROW: `firstRef`, `secondRef`: valid during the call.
    private static boolean comesBefore(_SetOperationCurveRay firstRef,
        _SetOperationCurveRay secondRef, int solid)
    {
        if ( firstRef.getPlace()[solid] != secondRef.getPlace()[solid] ) {
            return firstRef.getPlace()[solid] < secondRef.getPlace()[solid];
        }
        if ( firstRef.getAlongSpoke()[solid] != secondRef.getAlongSpoke()[solid] ) {
            return secondRef.getAlongSpoke()[solid];
        }
        return firstRef.getAngle()[solid] > secondRef.getAngle()[solid];
    }

    /// BORROW: `contactRef`: valid during the call.
    private void sortAround(_Contact contactRef, int solid)
    {
        ArrayList<_SetOperationCurveRay> rays = contactRef.getAround().get(solid);
        int n = rays.size();
        int i;
        int j;

        for ( i = 1; i < n; i++ ) {
            /// BORROW: element of `rays`; valid in this method.
            _SetOperationCurveRay rayRef = rays.get(i);
            for ( j = i; j > 0 && comesBefore(rayRef, rays.get(j - 1), solid);
                  j-- ) {
                rays.set(j, rays.get(j - 1));
            }
            rays.set(j, rayRef);
        }
        for ( i = 0; i < n; i++ ) {
            if ( rays.get(i).getInsideAfter()[solid] !=
                 rays.get((i + 1) % n).getInsideBefore()[solid] ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: inconsistent sides around the " +
                    "contact point " + rays.get(i).getPosition() + " of solid " +
                    (solid == A ? "A" : "B"));
            }
        }
    }

    //= Contacts that make the result non-manifold =========================

    private static NonManifoldBooleanResultException touching(Vector3Dd point,
        String how)
    {
        return new NonManifoldBooleanResultException(
            "The parts of the two solids that make the result touch only " +
            how + " at " + point + ": the result is non-manifold; rejected");
    }

    /**
    A contact that the curve does not pass through. The whole neighborhood
    of each solid is on one side; when the result takes both, it has two
    sheets of surface at the point.
    */
    /// BORROW: `contactRef`: valid during the call.
    private void checkIsolatedContact(_Contact contactRef,
        ArrayList<_SetOperationCurveRay> meetings)
    {
        boolean insideA;
        boolean insideB;

        if ( !meetings.isEmpty() ) {
            // Kept on both sides has been rejected for each meeting
            return;
        }
        insideA = contactRef.getSide()[B].pointsInside(
            contactRef.getSide()[A].directionInSector(0, 0.5));
        insideB = contactRef.getSide()[A].pointsInside(
            contactRef.getSide()[B].directionInSector(0, 0.5));
        if ( isKept(A, insideA) && isKept(B, insideB) ) {
            throw touching(contactRef.getSide()[A].getPosition(), "at a point");
        }
    }

    /**
    The sectors that the result takes from both solids are linked by the
    rays. They must make one neighborhood: with more than one, sheets of
    surface that are not joined meet at the point.
    */
    /// BORROW: `contactRef`: valid during the call.
    private void checkSingleNeighborhood(_Contact contactRef)
    {
        ArrayList<_SetOperationCurveRay> aroundA = contactRef.getAround().get(A);
        /// BORROW: element of `aroundA`; valid in this method.
        _SetOperationCurveRay startRef = aroundA.get(0);
        /// BORROW: `startRef`; valid in this method.
        _SetOperationCurveRay rayRef = startRef;
        int steps = 0;

        do {
            rayRef = acrossKept(contactRef, rayRef, A);
            rayRef = acrossKept(contactRef, rayRef, B);
            steps += 2;
        } while ( rayRef != startRef && steps <= aroundA.size() );
        if ( steps != aroundA.size() ) {
            throw touching(startRef.getPosition(), "at a point");
        }
    }

    /** The ray at the other end of the kept sectors next to `rayRef`. */
    /// BORROW: `contactRef`, `rayRef`: valid during the call.
    /// ARENA (return): ray of `_SetOperationContext.rays`; released with the context.
    private _SetOperationCurveRay acrossKept(_Contact contactRef,
        _SetOperationCurveRay rayRef, int solid)
    {
        ArrayList<_SetOperationCurveRay> rays = contactRef.getAround().get(solid);
        int i = rays.indexOf(rayRef);
        int n = rays.size();

        return isKept(solid, rayRef.getInsideAfter()[solid]) ?
            rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
    }

    //= Null edges =========================================================

    /// BORROW: `contactRef`: valid during the call.
    private void insertNullEdges(_Contact contactRef)
    {
        ArrayList<_SetOperationCurveRay> aroundA = contactRef.getAround().get(A);
        ArrayList<_SetOperationCurveRay> aroundB = contactRef.getAround().get(B);
        ArrayList<ArrayList<_Token>> tokens =
            new ArrayList<ArrayList<_Token>>();
        _PolyhedralBoundedSolidVertex[] center =
            new _PolyhedralBoundedSolidVertex[2];
        int k;

        if ( aroundA.isEmpty() ) {
            return;
        }
        for ( k = 0; k < 2; k++ ) {
            tokens.add(tokensAround(contactRef, k));
            center[k] = contactRef.getVertex()[k] != null ? contactRef.getVertex()[k] :
                pointInsideFace(k, contactRef.getSide()[k], tokens.get(k));
        }
        while ( !aroundA.isEmpty() ) {
            int[] pair = findPair(aroundA, aroundB);
            /// BORROW: element of `aroundA`; valid in this method.
            _SetOperationCurveRay firstRef = aroundA.get(pair[0]);
            /// BORROW: element of `aroundA`; valid in this method.
            _SetOperationCurveRay secondRef =
                aroundA.get((pair[0] + 1) % aroundA.size());
            /// ARENA: ray of `_SetOperationContext.rays`; released with the context.
            _SetOperationCurveRay firstBRef = pair[1] == 1 ? firstRef : secondRef;
            /// ARENA: ray of `_SetOperationContext.rays`; released with the context.
            _SetOperationCurveRay secondBRef = pair[1] == 1 ? secondRef : firstRef;

            center[A] = separate(A, tokens.get(A), firstRef, secondRef, center[A]);
            center[B] = separate(B, tokens.get(B), firstBRef, secondBRef, center[B]);
            ctx.getSonea().add(firstRef.getEnd()[A].getParentEdge());
            ctx.getSoneb().add(firstRef.getEnd()[B].getParentEdge());
            ctx.getRays().add(firstRef);
            ctx.getRays().add(secondRef);
            aroundA.remove(firstRef);
            aroundA.remove(secondRef);
            aroundB.remove(firstRef);
            aroundB.remove(secondRef);
            ctx.getInsideByVertex().put(center[A],
                Boolean.valueOf(firstRef.getInsideBefore()[A]));
            ctx.getInsideByVertex().put(center[B],
                Boolean.valueOf(firstBRef.getInsideBefore()[B]));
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
    private int[] findPair(ArrayList<_SetOperationCurveRay> aroundA,
        ArrayList<_SetOperationCurveRay> aroundB)
    {
        int n = aroundA.size();
        int[] found = null;
        int i;
        int order;

        for ( i = 0; i < n; i++ ) {
            /// BORROW: element of `aroundA`; valid in this method.
            _SetOperationCurveRay firstRef = aroundA.get(i);
            /// BORROW: element of `aroundA`; valid in this method.
            _SetOperationCurveRay secondRef = aroundA.get((i + 1) % n);
            int j = aroundB.indexOf(firstRef);
            for ( order = 1; order >= -1; order -= 2 ) {
                if ( aroundB.get((j + order + n) % n) != secondRef ) {
                    continue;
                }
                // Better when the result takes one of the two parts
                // between the rays: the null edge then joins that part to
                // the rest, and the vertex of the result stays one.
                boolean keptA = isKept(A, firstRef.getInsideAfter()[A]);
                boolean keptB = isKept(B, order == 1 ?
                    firstRef.getInsideAfter()[B] : firstRef.getInsideBefore()[B]);
                if ( keptA != keptB ) {
                    return new int[] { i, order };
                }
                if ( found == null ) {
                    found = new int[] { i, order };
                }
            }
        }
        if ( found == null ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the intersection curve crosses itself " +
                "at " + aroundA.get(0).getPosition());
        }
        return found;
    }

    /**
    The spokes and rays around a neighborhood, in walking order. An edge
    along which the curve runs stays with the surface inside the other
    solid: the ray goes to its other side. The choice is free, but it must
    be the same at the two ends of the edge.
    */
    /// BORROW: `contactRef`: valid during the call.
    private static ArrayList<_Token> tokensAround(_Contact contactRef, int solid)
    {
        /// BORROW: element of the `sideRef` of the contact; valid in this method.
        _SetOperationNeighborhood sideRef = contactRef.getSide()[solid];
        ArrayList<_SetOperationCurveRay> rays = contactRef.getAround().get(solid);
        ArrayList<_Token> tokens = new ArrayList<_Token>();
        int next = 0;
        int i;

        for ( i = 0; i < sideRef.numberOfSectors(); i++ ) {
            while ( next < rays.size() && rays.get(next).getPlace()[solid] == i &&
                    !rays.get(next).getAlongSpoke()[solid] ) {
                tokens.add(new _Token(null, rays.get(next)));
                next++;
            }
            /// ARENA: ray of `_SetOperationContext.rays`, or null; released with the context.
            _SetOperationCurveRay alongRef = next < rays.size() &&
                rays.get(next).getPlace()[solid] == i ? rays.get(next) : null;
            if ( alongRef != null ) {
                next++;
                if ( !alongRef.getInsideBefore()[solid] ) {
                    tokens.add(new _Token(null, alongRef));
                }
            }
            if ( sideRef.getFace() == null ) {
                tokens.add(new _Token(sideRef.getSpokes().get(i), null));
            }
            if ( alongRef != null && alongRef.getInsideBefore()[solid] ) {
                tokens.add(new _Token(null, alongRef));
            }
        }
        return tokens;
    }

    private int nextVertexId(int solid)
    {
        return _PolyhedralBoundedSolidIdNamespace.nextVertexId(solidsRef[solid],
            solidsRef[1 - solid], idNamespaceRef);
    }

    /**
    Adds a vertex inside a face, as a ring of its own, and its only
    half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
    */
    /// BORROW: `sideRef`: valid during the call.
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex pointInsideFace(int solid,
        _SetOperationNeighborhood sideRef, ArrayList<_Token> tokens)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef =
            sideRef.getFace().getBoundariesList().get(0).getBoundaryStartHalfEdge();

        PolyhedralBoundedSolidEulerOperators.lmev(solidsRef[solid], heRef, heRef,
            nextVertexId(solid), sideRef.getPosition());
        heRef = heRef.previous();
        PolyhedralBoundedSolidEulerOperators.lkemr(solidsRef[solid],
            heRef.mirrorHalfEdge(), heRef);
        tokens.add(new _Token(heRef, null));
        return heRef.getStartingVertex();
    }

    /// BORROW: `rayRef`: valid during the call.
    private static int indexOf(ArrayList<_Token> tokens,
        _SetOperationCurveRay rayRef)
    {
        int i;

        for ( i = 0; i < tokens.size(); i++ ) {
            if ( tokens.get(i).getRay() == rayRef ) {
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
    /// BORROW: `firstRef`, `secondRef`, `centerRef`: valid during the call.
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex separate(int solid,
        ArrayList<_Token> tokens, _SetOperationCurveRay firstRef,
        _SetOperationCurveRay secondRef, _PolyhedralBoundedSolidVertex centerRef)
    {
        ArrayList<_Token> rest = new ArrayList<_Token>();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge firstInsideRef = null;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge firstOutsideRef = null;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge toRestRef;
        int n = tokens.size();
        int start = indexOf(tokens, firstRef);
        boolean between = true;
        int i;

        for ( i = 1; i < n; i++ ) {
            _Token token = tokens.get((start + i) % n);
            if ( token.getRay() == secondRef ) {
                between = false;
                continue;
            }
            if ( between ) {
                if ( firstInsideRef == null ) {
                    firstInsideRef = token.getHalfEdge();
                }
                continue;
            }
            if ( firstOutsideRef == null ) {
                firstOutsideRef = token.getHalfEdge();
            }
            rest.add(token);
        }

        boolean isStrut = firstInsideRef == null || firstOutsideRef == null;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge fromRef =
            firstInsideRef != null ? firstInsideRef : firstOutsideRef;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge toRef =
            firstOutsideRef != null ? firstOutsideRef : firstInsideRef;
        PolyhedralBoundedSolidEulerOperators.lmev(solidsRef[solid], fromRef, toRef,
            nextVertexId(solid), centerRef.getPosition());
        toRestRef = toRef.previous();

        // `toRestRef` starts at the new vertex. The new vertex takes what is
        // between the rays, except when that is everything the vertex had:
        // then the new one stays alone with the rest.
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge fromRestRef = toRestRef.mirrorHalfEdge();
        if ( isStrut && firstInsideRef != null ) {
            fromRestRef = toRestRef;
            toRestRef = fromRestRef.mirrorHalfEdge();
        }
        firstRef.getEnd()[solid] = fromRestRef;
        secondRef.getEnd()[solid] = toRestRef;
        ctx.getInsideByVertex().put(toRestRef.getStartingVertex(),
            Boolean.valueOf(firstRef.getInsideAfter()[solid]));
        tokens.clear();
        tokens.add(new _Token(fromRestRef, null));
        for ( i = 0; i < rest.size(); i++ ) {
            // A vertex without edges gives its half-edge to the null edge
            if ( rest.get(i).getHalfEdge() != fromRestRef ) {
                tokens.add(rest.get(i));
            }
        }
        return fromRestRef.getStartingVertex();
    }
}
