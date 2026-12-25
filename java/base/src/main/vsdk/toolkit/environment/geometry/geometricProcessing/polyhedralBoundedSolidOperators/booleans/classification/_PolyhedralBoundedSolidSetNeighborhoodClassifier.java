//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
        final _SetOperationNeighborhood[] side =
            new _SetOperationNeighborhood[2];
        final _PolyhedralBoundedSolidVertex[] vertex =
            new _PolyhedralBoundedSolidVertex[2];
        _PolyhedralBoundedSolidFace face;
        final ArrayList<ArrayList<_SetOperationCurveRay>> around =
            new ArrayList<ArrayList<_SetOperationCurveRay>>();

        /** Faces of A, and the face of B on the same plane for each one. */
        final ArrayList<_PolyhedralBoundedSolidFace> coplanarOfA =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        final ArrayList<_PolyhedralBoundedSolidFace> coplanarOfB =
            new ArrayList<_PolyhedralBoundedSolidFace>();

        _Contact()
        {
            around.add(new ArrayList<_SetOperationCurveRay>());
            around.add(new ArrayList<_SetOperationCurveRay>());
        }

        void addCoplanarFaces(_PolyhedralBoundedSolidFace faceOfA,
            _PolyhedralBoundedSolidFace faceOfB)
        {
            coplanarOfA.add(faceOfA);
            coplanarOfB.add(faceOfB);
        }

        void buildNeighborhoods(
            IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd> normals)
        {
            int k;

            for ( k = 0; k < 2; k++ ) {
                side[k] = vertex[k] != null ?
                    new _SetOperationNeighborhood(vertex[k], normals) :
                    new _SetOperationNeighborhood(face,
                        vertex[1 - k].getPosition(), normals);
            }
        }
    }

    /**
    What is found walking around a vertex while null edges are inserted:
    a half-edge that starts at it, or a ray in one of its corners.
    */
    private static final class _Token
    {
        final _PolyhedralBoundedSolidHalfEdge halfEdge;
        final _SetOperationCurveRay ray;

        _Token(_PolyhedralBoundedSolidHalfEdge halfEdge,
            _SetOperationCurveRay ray)
        {
            this.halfEdge = halfEdge;
            this.ray = ray;
        }
    }

    private final int operation;
    private final PolyhedralBoundedSolid[] solids;
    private final _SetOperationContext ctx;
    private final IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd>
        faceNormals =
            new IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd>();

    /** Vertex or face of the other solid that each vertex touches. */
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex> vertexContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidVertex>();
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace> faceContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidFace>();

    private final IdentityHashMap<_PolyhedralBoundedSolidVertex, _Contact>
        contactOf =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex, _Contact>();

    private _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
        PolyhedralBoundedSolid solidA, PolyhedralBoundedSolid solidB,
        _SetOperationContext ctx)
    {
        operation = op;
        this.solids = new PolyhedralBoundedSolid[] { solidA, solidB };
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
    static void classify(int op, PolyhedralBoundedSolid solidA,
        PolyhedralBoundedSolid solidB, _SetOperationContext ctx)
    {
        _PolyhedralBoundedSolidSetNeighborhoodClassifier classifier =
            new _PolyhedralBoundedSolidSetNeighborhoodClassifier(op, solidA,
                solidB, ctx);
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
            _Contact contact = new _Contact();
            contact.vertex[A] = found.getVa();
            contact.vertex[B] = found.getVb();
            contacts.add(contact);
        }
        for ( i = 0; i < ctx.getSonva().size(); i++ ) {
            addVertexOnFace(ctx.getSonva().get(i), A, contacts);
        }
        for ( i = 0; i < ctx.getSonvb().size(); i++ ) {
            addVertexOnFace(ctx.getSonvb().get(i), B, contacts);
        }
        for ( i = 0; i < contacts.size(); i++ ) {
            _Contact contact = contacts.get(i);
            contact.buildNeighborhoods(faceNormals);
            contactOf.put(contact.vertex[A], contact);
            contactOf.put(contact.vertex[B], contact);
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
    private boolean isFree(_PolyhedralBoundedSolidVertex v)
    {
        return !vertexContacts.containsKey(v) && !faceContacts.containsKey(v);
    }

    private void addVertexOnFace(
        _PolyhedralBoundedSolidSetOperatorVertexFace found, int solidOfVertex,
        ArrayList<_Contact> contacts)
    {
        if ( !isFree(found.getV()) ) {
            return;
        }
        faceContacts.put(found.getV(), found.getF());
        _Contact contact = new _Contact();
        contact.vertex[solidOfVertex] = found.getV();
        contact.face = found.getF();
        contacts.add(contact);
    }

    /** True when generate found the vertex in contact with the face. */
    private boolean touches(_PolyhedralBoundedSolidVertex v,
        _PolyhedralBoundedSolidFace face)
    {
        _PolyhedralBoundedSolidVertex other = vertexContacts.get(v);

        if ( other == null ) {
            return faceContacts.get(v) == face;
        }
        _PolyhedralBoundedSolidHalfEdge he = other.getEmanatingHalfEdge();
        do {
            if ( he.getParentLoop().getParentFace() == face ) {
                return true;
            }
            he = he.mirrorHalfEdge().next();
        } while ( he != other.getEmanatingHalfEdge() );
        return false;
    }

    //= Relative position of two sectors ===================================

    /**
    Finds the pairs of faces that lie on one plane where they overlap around
    a contact. The overlap is a polygon, and the two faces are on one plane
    there when all its corners are contacts. Away from it the faces can be
    apart, when there is a small angle between them.
    */
    private void findCoplanarFaces(_Contact contact)
    {
        _SetOperationNeighborhood a = contact.side[A];
        _SetOperationNeighborhood b = contact.side[B];
        int i;
        int j;
        int k;

        for ( i = 0; i < a.numberOfSectors(); i++ ) {
            for ( j = 0; j < b.numberOfSectors(); j++ ) {
                _PolyhedralBoundedSolidFace faceOfA = a.faceOfSector(i);
                _PolyhedralBoundedSolidFace faceOfB = b.faceOfSector(j);
                double sine = a.getNormals().get(i).crossProduct(b.getNormals().get(j))
                    .length();
                if ( areCoplanar(contact, faceOfA, faceOfB) ||
                     sine >= NEARLY_PARALLEL ) {
                    continue;
                }
                if ( sine <= ctx.getReachFactor() *
                         numericContext.unitVectorTolerance() ) {
                    contact.addCoplanarFaces(faceOfA, faceOfB);
                }
                else if ( haveDifferentDirections(
                              sharedSpokes(contact, faceOfA, faceOfB)) ) {
                    ArrayList<_Contact> corners = cornersOfOverlap(contact,
                        faceOfA, faceOfB);
                    for ( k = 0; corners != null && k < corners.size();
                          k++ ) {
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
    private ArrayList<_Contact> cornersOfOverlap(_Contact first,
        _PolyhedralBoundedSolidFace faceOfA,
        _PolyhedralBoundedSolidFace faceOfB)
    {
        ArrayList<_Contact> corners = new ArrayList<_Contact>();
        int i;
        int j;

        corners.add(first);
        for ( i = 0; i < corners.size(); i++ ) {
            ArrayList<_PolyhedralBoundedSolidHalfEdge> shared =
                sharedSpokes(corners.get(i), faceOfA, faceOfB);
            _Contact neighbor = null;
            boolean hasTwo = false;
            for ( j = 0; j < shared.size(); j++ ) {
                _Contact next = contactOf.get(
                    shared.get(j).next().getStartingVertex());
                hasTwo = hasTwo || neighbor != null && next != neighbor;
                neighbor = next;
                if ( !corners.contains(next) ) {
                    corners.add(next);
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
    private ArrayList<_PolyhedralBoundedSolidHalfEdge> sharedSpokes(
        _Contact contact, _PolyhedralBoundedSolidFace faceOfA,
        _PolyhedralBoundedSolidFace faceOfB)
    {
        ArrayList<_PolyhedralBoundedSolidHalfEdge> shared =
            new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

        addSharedSpokes(contact.side[A], faceOfA, faceOfB, shared);
        addSharedSpokes(contact.side[B], faceOfB, faceOfA, shared);
        return shared;
    }

    private void addSharedSpokes(_SetOperationNeighborhood side,
        _PolyhedralBoundedSolidFace own, _PolyhedralBoundedSolidFace other,
        ArrayList<_PolyhedralBoundedSolidHalfEdge> shared)
    {
        int i;

        for ( i = 0; i < side.getSpokes().size(); i++ ) {
            if ( (side.faceOfSector(i) == own ||
                  side.faceOfSector(side.nextSector(i)) == own) &&
                 touches(side.spokeEnd(i), other) ) {
                shared.add(side.getSpokes().get(i));
            }
        }
    }

    private static boolean areCoplanar(_Contact contact,
        _PolyhedralBoundedSolidFace faceOfA,
        _PolyhedralBoundedSolidFace faceOfB)
    {
        int i;

        for ( i = 0; i < contact.coplanarOfA.size(); i++ ) {
            if ( contact.coplanarOfA.get(i) == faceOfA &&
                 contact.coplanarOfB.get(i) == faceOfB ) {
                return true;
            }
        }
        return false;
    }

    private static boolean areCoplanar(_Contact contact, int solid,
        int sector, int otherSector)
    {
        _PolyhedralBoundedSolidFace own =
            contact.side[solid].faceOfSector(sector);
        _PolyhedralBoundedSolidFace other =
            contact.side[1 - solid].faceOfSector(otherSector);

        return solid == A ? areCoplanar(contact, own, other) :
            areCoplanar(contact, other, own);
    }

    /**
    Side of the plane of a sector on which a spoke of the other solid goes:
    1 outwards, -1 inwards, 0 along it. What generate found in contact with
    the face goes along it.
    */
    private int sideOfSpoke(_SetOperationNeighborhood own, int spoke,
        _SetOperationNeighborhood other, int otherSector)
    {
        if ( touches(own.spokeEnd(spoke), other.faceOfSector(otherSector)) ) {
            return 0;
        }
        return (int)Math.signum(own.getSpokeVectors().get(spoke).dotProduct(
            other.getNormals().get(otherSector)));
    }

    //= Rays of the curve ==================================================

    private void findRays(_Contact contact)
    {
        _SetOperationNeighborhood a = contact.side[A];
        _SetOperationNeighborhood b = contact.side[B];
        ArrayList<_SetOperationCurveRay> meetings =
            new ArrayList<_SetOperationCurveRay>();
        int i;
        int j;

        for ( i = 0; i < a.getSpokes().size(); i++ ) {
            j = spokeAlong(a, i, b);
            if ( j >= 0 ) {
                meetings.add(meeting(contact, a.getSpokeVectors().get(i), i, true,
                    j, true));
                continue;
            }
            j = sectorAlong(a, i, b);
            if ( j >= 0 ) {
                meetings.add(meeting(contact, a.getSpokeVectors().get(i), i, true,
                    j, false));
            }
        }
        for ( j = 0; j < b.getSpokes().size(); j++ ) {
            if ( spokeAlong(b, j, a) < 0 ) {
                i = sectorAlong(b, j, a);
                if ( i >= 0 ) {
                    meetings.add(meeting(contact, b.getSpokeVectors().get(j), i,
                        false, j, true));
                }
            }
        }
        for ( i = 0; i < a.numberOfSectors(); i++ ) {
            for ( j = 0; j < b.numberOfSectors(); j++ ) {
                addCrossing(contact, i, j, 1, meetings);
                addCrossing(contact, i, j, -1, meetings);
            }
        }

        for ( i = 0; i < meetings.size(); i++ ) {
            _SetOperationCurveRay ray = meetings.get(i);
            boolean crossesA = ray.getInsideBefore()[A] != ray.getInsideAfter()[A];
            boolean crossesB = ray.getInsideBefore()[B] != ray.getInsideAfter()[B];
            if ( crossesA != crossesB ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two solids disagree about the " +
                    "intersection curve at " + ray.getPosition());
            }
            if ( crossesA ) {
                contact.around.get(A).add(ray);
                contact.around.get(B).add(ray);
            }
            else if ( isKept(A, ray.getInsideBefore()[A]) &&
                      isKept(B, ray.getInsideBefore()[B]) ) {
                throw touching(ray.getPosition(), "along an edge");
            }
        }
        sortAround(contact, A);
        sortAround(contact, B);
        if ( contact.around.get(A).isEmpty() ) {
            checkIsolatedContact(contact, meetings);
        }
        else {
            checkSingleNeighborhood(contact);
        }
    }

    /** Spoke of `other` with the same two ends as that of `own`, or -1. */
    private int spokeAlong(_SetOperationNeighborhood own, int spoke,
        _SetOperationNeighborhood other)
    {
        _PolyhedralBoundedSolidVertex end =
            vertexContacts.get(own.spokeEnd(spoke));
        int i;

        for ( i = 0; end != null && i < other.getSpokes().size(); i++ ) {
            if ( other.spokeEnd(i) == end ) {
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
    private int sectorAlong(_SetOperationNeighborhood own, int spoke,
        _SetOperationNeighborhood other)
    {
        Vector3Dd vector = own.getSpokeVectors().get(spoke);
        double best = Double.MAX_VALUE;
        int found = -1;
        int i;

        for ( i = 0; i < other.numberOfSectors(); i++ ) {
            double distance = Math.abs(vector.dotProduct(
                other.getNormals().get(i)));
            if ( distance < best &&
                 touches(own.spokeEnd(spoke), other.faceOfSector(i)) &&
                 other.sectorContains(i, vector) ) {
                best = distance;
                found = i;
            }
        }
        return found;
    }

    private _SetOperationCurveRay meeting(_Contact contact, Vector3Dd vector,
        int placeA, boolean alongSpokeA, int placeB, boolean alongSpokeB)
    {
        _SetOperationCurveRay ray = new _SetOperationCurveRay(
            contact.side[A].getPosition(), new Vector3Dd(vector).normalized());
        int k;

        ray.getPlace()[A] = placeA;
        ray.getPlace()[B] = placeB;
        ray.getAlongSpoke()[A] = alongSpokeA;
        ray.getAlongSpoke()[B] = alongSpokeB;
        for ( k = 0; k < 2; k++ ) {
            if ( !ray.getAlongSpoke()[k] ) {
                ray.getAngle()[k] = contact.side[k].angleInSector(ray.getPlace()[k],
                    ray.getDirection());
                ray.getFace()[k] = contact.side[k].faceOfSector(ray.getPlace()[k]);
            }
        }
        if ( alongSpokeA ) {
            nameEdge(ray, _SetOperationCurveRay.ALONG_EDGE_OF_A,
                contact.side[A].getSpokes().get(placeA));
        }
        else if ( alongSpokeB ) {
            nameEdge(ray, _SetOperationCurveRay.ALONG_EDGE_OF_B,
                contact.side[B].getSpokes().get(placeB));
        }
        else {
            ray.setSegmentKind(_SetOperationCurveRay.ACROSS_TWO_FACES);
            ray.setSegmentId1(ray.getFace()[A].getId());
            ray.setSegmentId2(ray.getFace()[B].getId());
        }
        if ( alongSpokeA || alongSpokeB ) {
            classifySides(contact, ray);
        }
        return ray;
    }

    private static void nameEdge(_SetOperationCurveRay ray, int kind,
        _PolyhedralBoundedSolidHalfEdge he)
    {
        int first = he.getStartingVertex().getId();
        int second = he.next().getStartingVertex().getId();

        ray.setSegmentKind(kind);
        ray.setSegmentId1(Math.min(first, second));
        ray.setSegmentId2(Math.max(first, second));
    }

    /**
    Adds the line of sector `i` of A and sector `j` of B, in one of its two
    directions, when it goes through the inside of both. On each solid it
    leaves the spokes of the sector on the two sides of the plane of the
    other one, so only the sides are looked at.
    */
    private void addCrossing(_Contact contact, int i, int j, int sign,
        ArrayList<_SetOperationCurveRay> meetings)
    {
        if ( areCoplanar(contact, A, i, j) ||
             !crosses(contact, A, i, j, sign) ||
             !crosses(contact, B, j, i, -sign) ) {
            return;
        }
        _SetOperationCurveRay ray = meeting(contact,
            contact.side[A].getNormals().get(i).crossProduct(
                contact.side[B].getNormals().get(j)).multiply(sign), i, false, j,
            false);
        ray.getInsideBefore()[A] = sign > 0;
        ray.getInsideAfter()[A] = sign < 0;
        ray.getInsideBefore()[B] = sign < 0;
        ray.getInsideAfter()[B] = sign > 0;
        meetings.add(ray);
    }

    /**
    True when the sector of `solid` contains the direction `sign` times its
    normal by the one of the sector of the other solid.
    */
    private boolean crosses(_Contact contact, int solid, int sector,
        int otherSector, int sign)
    {
        _SetOperationNeighborhood own = contact.side[solid];
        _SetOperationNeighborhood other = contact.side[1 - solid];

        if ( own.getFace() != null ) {
            return true;
        }
        boolean afterOwnSpoke = sign * sideOfSpoke(own, sector, other,
            otherSector) > 0;
        boolean beforePreviousSpoke = sign * sideOfSpoke(own,
            own.previousSpoke(sector), other, otherSector) < 0;
        return own.angleOfSector(sector) > Math.PI + STRAIGHT ?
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
    private void classifySides(_Contact contact, _SetOperationCurveRay ray)
    {
        Vector3Dd axis = null;
        double[][] angle = new double[2][2];
        int[][] coplanarWith = { { -1, -1 }, { -1, -1 } };
        int k;
        int h;
        int g;

        for ( k = 0; k < 2; k++ ) {
            for ( h = 0; h < 2; h++ ) {
                Vector3Dd halfPlane = halfPlane(contact.side[k], ray, k, h);
                if ( axis == null ) {
                    axis = halfPlane;
                }
                angle[k][h] = turn(axis, halfPlane, ray.getDirection());
            }
        }
        for ( h = 0; h < 2; h++ ) {
            for ( g = 0; g < 2; g++ ) {
                int i = sectorOf(contact.side[A], ray, A, h);
                int j = sectorOf(contact.side[B], ray, B, g);
                boolean isSame = contact.side[A].getNormals().get(i).dotProduct(
                    contact.side[B].getNormals().get(j)) > 0.0;
                double difference = wrapped(angle[A][h] - angle[B][g]);
                if ( Math.abs(difference) > NEARLY_PARALLEL ) {
                    continue;
                }
                if ( areCoplanar(contact, A, i, j) ) {
                    angle[A][h] = angle[B][g];
                    coplanarWith[A][h] = isSame ? ON_SAME : ON_OPPOSITE;
                    coplanarWith[B][g] = coplanarWith[A][h];
                    continue;
                }
                // Outwards of B is counterclockwise of its first half-plane
                // and clockwise of the second one
                int side = sideOfHalfPlane(contact, ray, h, i, j);
                if ( (g == 0 ? side : -side) * difference < 0.0 ) {
                    angle[A][h] = angle[B][g] - difference;
                }
            }
        }
        for ( k = 0; k < 2; k++ ) {
            ray.getInsideBefore()[k] = countsAsInside(k, stateOf(angle,
                coplanarWith, k, 0), operation);
            ray.getInsideAfter()[k] = countsAsInside(k, stateOf(angle,
                coplanarWith, k, 1), operation);
        }
    }

    private static int stateOf(double[][] angle, int[][] coplanarWith,
        int solid, int which)
    {
        double[] other = angle[1 - solid];

        if ( coplanarWith[solid][which] >= 0 ) {
            return coplanarWith[solid][which];
        }
        return positive(angle[solid][which] - other[1]) <
            positive(other[0] - other[1]) ? IN : OUT;
    }

    private static int sectorOf(_SetOperationNeighborhood side,
        _SetOperationCurveRay ray, int solid, int which)
    {
        return which == 1 && ray.getAlongSpoke()[solid] ?
            side.nextSector(ray.getPlace()[solid]) : ray.getPlace()[solid];
    }

    private static Vector3Dd halfPlane(_SetOperationNeighborhood side,
        _SetOperationCurveRay ray, int solid, int which)
    {
        Vector3Dd normal = side.getNormals().get(sectorOf(side, ray, solid,
            which));

        return (which == 0 ? normal.crossProduct(ray.getDirection()) :
            ray.getDirection().crossProduct(normal)).normalized();
    }

    /**
    Side of the plane of sector `j` of B on which half-plane `which` of A
    lies, taken from the other spoke of its sector `i`; 0 when that spoke
    does not tell.
    */
    private int sideOfHalfPlane(_Contact contact, _SetOperationCurveRay ray,
        int which, int i, int j)
    {
        _SetOperationNeighborhood a = contact.side[A];

        if ( !ray.getAlongSpoke()[A] ) {
            return 0;
        }
        double angle = a.angleOfSector(i);
        if ( Math.abs(angle - Math.PI) < STRAIGHT ) {
            return 0;
        }
        int side = sideOfSpoke(a, which == 0 ? a.previousSpoke(i) : i,
            contact.side[B], j);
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

    private static boolean comesBefore(_SetOperationCurveRay first,
        _SetOperationCurveRay second, int solid)
    {
        if ( first.getPlace()[solid] != second.getPlace()[solid] ) {
            return first.getPlace()[solid] < second.getPlace()[solid];
        }
        if ( first.getAlongSpoke()[solid] != second.getAlongSpoke()[solid] ) {
            return second.getAlongSpoke()[solid];
        }
        return first.getAngle()[solid] > second.getAngle()[solid];
    }

    private void sortAround(_Contact contact, int solid)
    {
        ArrayList<_SetOperationCurveRay> rays = contact.around.get(solid);
        int n = rays.size();
        int i;
        int j;

        for ( i = 1; i < n; i++ ) {
            _SetOperationCurveRay ray = rays.get(i);
            for ( j = i; j > 0 && comesBefore(ray, rays.get(j - 1), solid);
                  j-- ) {
                rays.set(j, rays.get(j - 1));
            }
            rays.set(j, ray);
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
    private void checkIsolatedContact(_Contact contact,
        ArrayList<_SetOperationCurveRay> meetings)
    {
        boolean insideA;
        boolean insideB;

        if ( !meetings.isEmpty() ) {
            // Kept on both sides has been rejected for each meeting
            return;
        }
        insideA = contact.side[B].pointsInside(
            contact.side[A].directionInSector(0, 0.5));
        insideB = contact.side[A].pointsInside(
            contact.side[B].directionInSector(0, 0.5));
        if ( isKept(A, insideA) && isKept(B, insideB) ) {
            throw touching(contact.side[A].getPosition(), "at a point");
        }
    }

    /**
    The sectors that the result takes from both solids are linked by the
    rays. They must make one neighborhood: with more than one, sheets of
    surface that are not joined meet at the point.
    */
    private void checkSingleNeighborhood(_Contact contact)
    {
        ArrayList<_SetOperationCurveRay> aroundA = contact.around.get(A);
        _SetOperationCurveRay start = aroundA.get(0);
        _SetOperationCurveRay ray = start;
        int steps = 0;

        do {
            ray = acrossKept(contact, ray, A);
            ray = acrossKept(contact, ray, B);
            steps += 2;
        } while ( ray != start && steps <= aroundA.size() );
        if ( steps != aroundA.size() ) {
            throw touching(start.getPosition(), "at a point");
        }
    }

    /** The ray at the other end of the kept sectors next to `ray`. */
    private _SetOperationCurveRay acrossKept(_Contact contact,
        _SetOperationCurveRay ray, int solid)
    {
        ArrayList<_SetOperationCurveRay> rays = contact.around.get(solid);
        int i = rays.indexOf(ray);
        int n = rays.size();

        return isKept(solid, ray.getInsideAfter()[solid]) ?
            rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
    }

    //= Null edges =========================================================

    private void insertNullEdges(_Contact contact)
    {
        ArrayList<_SetOperationCurveRay> aroundA = contact.around.get(A);
        ArrayList<_SetOperationCurveRay> aroundB = contact.around.get(B);
        ArrayList<ArrayList<_Token>> tokens =
            new ArrayList<ArrayList<_Token>>();
        _PolyhedralBoundedSolidVertex[] center =
            new _PolyhedralBoundedSolidVertex[2];
        int k;

        if ( aroundA.isEmpty() ) {
            return;
        }
        for ( k = 0; k < 2; k++ ) {
            tokens.add(tokensAround(contact, k));
            center[k] = contact.vertex[k] != null ? contact.vertex[k] :
                pointInsideFace(k, contact.side[k], tokens.get(k));
        }
        while ( !aroundA.isEmpty() ) {
            int[] pair = findPair(aroundA, aroundB);
            _SetOperationCurveRay first = aroundA.get(pair[0]);
            _SetOperationCurveRay second =
                aroundA.get((pair[0] + 1) % aroundA.size());
            _SetOperationCurveRay firstB = pair[1] == 1 ? first : second;
            _SetOperationCurveRay secondB = pair[1] == 1 ? second : first;

            center[A] = separate(A, tokens.get(A), first, second, center[A]);
            center[B] = separate(B, tokens.get(B), firstB, secondB, center[B]);
            ctx.getSonea().add(first.getEnd()[A].getParentEdge());
            ctx.getSoneb().add(first.getEnd()[B].getParentEdge());
            ctx.getRays().add(first);
            ctx.getRays().add(second);
            aroundA.remove(first);
            aroundA.remove(second);
            aroundB.remove(first);
            aroundB.remove(second);
            ctx.getInsideByVertex().put(center[A],
                Boolean.valueOf(first.getInsideBefore()[A]));
            ctx.getInsideByVertex().put(center[B],
                Boolean.valueOf(firstB.getInsideBefore()[B]));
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
            _SetOperationCurveRay first = aroundA.get(i);
            _SetOperationCurveRay second = aroundA.get((i + 1) % n);
            int j = aroundB.indexOf(first);
            for ( order = 1; order >= -1; order -= 2 ) {
                if ( aroundB.get((j + order + n) % n) != second ) {
                    continue;
                }
                // Better when the result takes one of the two parts
                // between the rays: the null edge then joins that part to
                // the rest, and the vertex of the result stays one.
                boolean keptA = isKept(A, first.getInsideAfter()[A]);
                boolean keptB = isKept(B, order == 1 ?
                    first.getInsideAfter()[B] : first.getInsideBefore()[B]);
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
    private static ArrayList<_Token> tokensAround(_Contact contact, int solid)
    {
        _SetOperationNeighborhood side = contact.side[solid];
        ArrayList<_SetOperationCurveRay> rays = contact.around.get(solid);
        ArrayList<_Token> tokens = new ArrayList<_Token>();
        int next = 0;
        int i;

        for ( i = 0; i < side.numberOfSectors(); i++ ) {
            while ( next < rays.size() && rays.get(next).getPlace()[solid] == i &&
                    !rays.get(next).getAlongSpoke()[solid] ) {
                tokens.add(new _Token(null, rays.get(next)));
                next++;
            }
            _SetOperationCurveRay along = next < rays.size() &&
                rays.get(next).getPlace()[solid] == i ? rays.get(next) : null;
            if ( along != null ) {
                next++;
                if ( !along.getInsideBefore()[solid] ) {
                    tokens.add(new _Token(null, along));
                }
            }
            if ( side.getFace() == null ) {
                tokens.add(new _Token(side.getSpokes().get(i), null));
            }
            if ( along != null && along.getInsideBefore()[solid] ) {
                tokens.add(new _Token(null, along));
            }
        }
        return tokens;
    }

    private int nextVertexId(int solid)
    {
        return _PolyhedralBoundedSolidIdNamespace.nextVertexId(solids[solid],
            solids[1 - solid], idNamespace);
    }

    /**
    Adds a vertex inside a face, as a ring of its own, and its only
    half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
    */
    private _PolyhedralBoundedSolidVertex pointInsideFace(int solid,
        _SetOperationNeighborhood side, ArrayList<_Token> tokens)
    {
        _PolyhedralBoundedSolidHalfEdge he =
            side.getFace().getBoundariesList().get(0).getBoundaryStartHalfEdge();

        PolyhedralBoundedSolidEulerOperators.lmev(solids[solid], he, he,
            nextVertexId(solid), side.getPosition());
        he = he.previous();
        PolyhedralBoundedSolidEulerOperators.lkemr(solids[solid],
            he.mirrorHalfEdge(), he);
        tokens.add(new _Token(he, null));
        return he.getStartingVertex();
    }

    private static int indexOf(ArrayList<_Token> tokens,
        _SetOperationCurveRay ray)
    {
        int i;

        for ( i = 0; i < tokens.size(); i++ ) {
            if ( tokens.get(i).ray == ray ) {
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
    private _PolyhedralBoundedSolidVertex separate(int solid,
        ArrayList<_Token> tokens, _SetOperationCurveRay first,
        _SetOperationCurveRay second, _PolyhedralBoundedSolidVertex center)
    {
        ArrayList<_Token> rest = new ArrayList<_Token>();
        _PolyhedralBoundedSolidHalfEdge firstInside = null;
        _PolyhedralBoundedSolidHalfEdge firstOutside = null;
        _PolyhedralBoundedSolidHalfEdge toRest;
        int n = tokens.size();
        int start = indexOf(tokens, first);
        boolean between = true;
        int i;

        for ( i = 1; i < n; i++ ) {
            _Token token = tokens.get((start + i) % n);
            if ( token.ray == second ) {
                between = false;
                continue;
            }
            if ( between ) {
                if ( firstInside == null ) {
                    firstInside = token.halfEdge;
                }
                continue;
            }
            if ( firstOutside == null ) {
                firstOutside = token.halfEdge;
            }
            rest.add(token);
        }

        boolean isStrut = firstInside == null || firstOutside == null;
        _PolyhedralBoundedSolidHalfEdge from =
            firstInside != null ? firstInside : firstOutside;
        _PolyhedralBoundedSolidHalfEdge to =
            firstOutside != null ? firstOutside : firstInside;
        PolyhedralBoundedSolidEulerOperators.lmev(solids[solid], from, to,
            nextVertexId(solid), center.getPosition());
        toRest = to.previous();

        // `toRest` starts at the new vertex. The new vertex takes what is
        // between the rays, except when that is everything the vertex had:
        // then the new one stays alone with the rest.
        _PolyhedralBoundedSolidHalfEdge fromRest = toRest.mirrorHalfEdge();
        if ( isStrut && firstInside != null ) {
            fromRest = toRest;
            toRest = fromRest.mirrorHalfEdge();
        }
        first.getEnd()[solid] = fromRest;
        second.getEnd()[solid] = toRest;
        ctx.getInsideByVertex().put(toRest.getStartingVertex(),
            Boolean.valueOf(first.getInsideAfter()[solid]));
        tokens.clear();
        tokens.add(new _Token(fromRest, null));
        for ( i = 0; i < rest.size(); i++ ) {
            // A vertex without edges gives its half-edge to the null edge
            if ( rest.get(i).halfEdge != fromRest ) {
                tokens.add(rest.get(i));
            }
        }
        return fromRest.getStartingVertex();
    }
}
