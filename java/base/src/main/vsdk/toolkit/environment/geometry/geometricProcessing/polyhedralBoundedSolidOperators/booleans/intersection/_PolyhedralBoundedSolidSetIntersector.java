//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFaceGeometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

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
final class _PolyhedralBoundedSolidSetIntersector
    extends _PolyhedralBoundedSolidOperator
{
    static final int A = 0;
    static final int B = 1;

    /** Distance, in tolerances, under which two elements touch. */
    private static final double REACH_IN_TOLERANCES = 2.0;

    /** Lists of contacts, as in program [MANT1988].15.1. */
    static final class GenerationResult
    {
        private final ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex>
            sonvv =
                new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex>();
        private final ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>
            sonva =
                new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>();
        private final ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>
            sonvb =
                new ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace>();

        ArrayList<_PolyhedralBoundedSolidSetOperatorVertexVertex> sonvv()
        {
            return sonvv;
        }

        ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonva()
        {
            return sonva;
        }

        ArrayList<_PolyhedralBoundedSolidSetOperatorVertexFace> sonvb()
        {
            return sonvb;
        }
    }

    /// BORROW: operand solid of the caller, edited in place.
    private final PolyhedralBoundedSolid[] solidsRef;
    private final double reach;
    private final GenerationResult result = new GenerationResult();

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

    /** Elements of each solid that are in the box of the other one. */
    /// ARENA: vertices of an operand solid; released with that solid.
    private final ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>>
        vertices = new ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>>();
    /// ARENA: edges of an operand solid; released with that solid.
    private final ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>> edges =
        new ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>>();

    /// BORROW: `aRef`, `bRef`: operand solid of the caller, edited in place.
    private _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid aRef,
        PolyhedralBoundedSolid bRef, double reach)
    {
        solidsRef = new PolyhedralBoundedSolid[] { aRef, bRef };
        this.reach = reach;
    }

    /**
    Distance under which two elements touch.
    @param factor part of the usual one
    */
    static double reach(double factor)
    {
        return factor * REACH_IN_TOLERANCES * numericContext.bigEpsilon();
    }

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand solid of the caller, edited in place.
    static GenerationResult setOpGenerate(PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef, double reachFactor)
    {
        _PolyhedralBoundedSolidSetIntersector intersector =
            new _PolyhedralBoundedSolidSetIntersector(inSolidARef, inSolidBRef,
                reach(reachFactor));

        intersector.selectElements();
        intersector.joinVerticesWithVertices();
        intersector.joinVerticesWithEdges(A);
        intersector.joinVerticesWithEdges(B);
        intersector.joinEdgesWithEdges();
        intersector.joinVerticesWithFaces(A);
        intersector.joinVerticesWithFaces(B);
        intersector.joinEdgesWithFaces(A);
        intersector.joinEdgesWithFaces(B);
        return intersector.result;
    }

    //= Elements ============================================================

    private void selectElements()
    {
        Vector3Dd[][] boxes = { box(solidsRef[A]), box(solidsRef[B]) };
        int k;
        int i;

        for ( k = 0; k < 2; k++ ) {
            ArrayList<_PolyhedralBoundedSolidVertex> nearVertices =
                new ArrayList<_PolyhedralBoundedSolidVertex>();
            ArrayList<_PolyhedralBoundedSolidEdge> nearEdges =
                new ArrayList<_PolyhedralBoundedSolidEdge>();
            Vector3Dd[] box = boxes[1 - k];

            for ( i = 0; i < solidsRef[k].getVerticesList().size(); i++ ) {
                /// ARENA: vertex of the solid's `verticesList`; released with the solid.
                _PolyhedralBoundedSolidVertex vRef =
                    solidsRef[k].getVerticesList().get(i);
                if ( boxesTouch(vRef.getPosition(), vRef.getPosition(), box[0], box[1]) ) {
                    nearVertices.add(vRef);
                }
            }
            for ( i = 0; i < solidsRef[k].getEdgesList().size(); i++ ) {
                /// ARENA: edge of the solid's `edgesList`; released with the solid.
                _PolyhedralBoundedSolidEdge eRef =
                    solidsRef[k].getEdgesList().get(i);
                if ( boxesTouch(start(eRef).getPosition(), end(eRef).getPosition(), box[0],
                         box[1]) ) {
                    nearEdges.add(eRef);
                }
            }
            vertices.add(nearVertices);
            edges.add(nearEdges);
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private static Vector3Dd[] box(PolyhedralBoundedSolid solidRef)
    {
        double[] minMax = solidRef.getMinMax();

        return new Vector3Dd[] {
            new Vector3Dd(minMax[0], minMax[1], minMax[2]),
            new Vector3Dd(minMax[3], minMax[4], minMax[5])
        };
    }

    /// BORROW: `eRef`: valid during the call.
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    private static _PolyhedralBoundedSolidVertex start(
        _PolyhedralBoundedSolidEdge eRef)
    {
        return eRef.getRightHalf().getStartingVertex();
    }

    /// BORROW: `eRef`: valid during the call.
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    private static _PolyhedralBoundedSolidVertex end(
        _PolyhedralBoundedSolidEdge eRef)
    {
        return eRef.getLeftHalf().getStartingVertex();
    }

    /** Each box is given by two opposite corners, in any order. */
    private boolean boxesTouch(Vector3Dd a, Vector3Dd b, Vector3Dd c,
        Vector3Dd d)
    {
        return intervalsTouch(a.x(), b.x(), c.x(), d.x()) &&
            intervalsTouch(a.y(), b.y(), c.y(), d.y()) &&
            intervalsTouch(a.z(), b.z(), c.z(), d.z());
    }

    /** The margin covers the positions that the joins change. */
    private boolean intervalsTouch(double a, double b, double c, double d)
    {
        double margin = 4.0 * reach;

        return Math.max(a, b) + margin >= Math.min(c, d) &&
            Math.max(c, d) + margin >= Math.min(a, b);
    }

    //= Contacts ============================================================

    /// BORROW: `vRef`: valid during the call.
    private boolean isFree(_PolyhedralBoundedSolidVertex vRef)
    {
        return !vertexContacts.containsKey(vRef) && !faceContacts.containsKey(vRef);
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

    /** Puts the vertex of `solid` at the position of the other one. */
    /// ARENA: `vRef`, `otherRef`: vertex of the solid's `verticesList`; released with the solid.
    private void join(int solid, _PolyhedralBoundedSolidVertex vRef,
        _PolyhedralBoundedSolidVertex otherRef)
    {
        _PolyhedralBoundedSolidSetOperatorVertexVertex contact =
            new _PolyhedralBoundedSolidSetOperatorVertexVertex();

        contact.setVa(solid == A ? vRef : otherRef);
        contact.setVb(solid == A ? otherRef : vRef);
        vRef.setPosition(otherRef.getPosition());
        vertexContacts.put(vRef, otherRef);
        vertexContacts.put(otherRef, vRef);
        result.sonvv.add(contact);
    }

    /// ARENA: `vRef`: vertex of the solid's `verticesList`; released with the solid.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private void join(int solid, _PolyhedralBoundedSolidVertex vRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        _PolyhedralBoundedSolidSetOperatorVertexFace contact =
            new _PolyhedralBoundedSolidSetOperatorVertexFace();

        contact.setV(vRef);
        contact.setF(faceRef);
        faceContacts.put(vRef, faceRef);
        (solid == A ? result.sonva : result.sonvb).add(contact);
    }

    /** Divides the edge; the part after `position` is a new edge. */
    /// BORROW: `eRef`: valid during the call.
    /// ARENA (return): vertex of the solid's `verticesList`; released with the solid.
    private _PolyhedralBoundedSolidVertex divide(int solid,
        _PolyhedralBoundedSolidEdge eRef, Vector3Dd position)
    {
        int id = idNamespaceRef != null ?
            idNamespaceRef.nextVertexId(solidsRef[solid], solidsRef[1 - solid]) :
            Math.max(solidsRef[A].getMaxVertexId(), solidsRef[B].getMaxVertexId()) +
                1;

        PolyhedralBoundedSolidEulerOperators.lmev(solidsRef[solid], eRef.getRightHalf(),
            eRef.getLeftHalf().next(), id, position);
        edges.get(solid).add(eRef.getRightHalf().previous().getParentEdge());
        return eRef.getRightHalf().getStartingVertex();
    }

    //= Vertices ============================================================

    private void joinVerticesWithVertices()
    {
        int i;
        int j;

        for ( i = 0; i < vertices.get(B).size(); i++ ) {
            /// ARENA: vertex of the solid's `verticesList`; released with the solid.
            _PolyhedralBoundedSolidVertex vRef = vertices.get(B).get(i);
            /// ARENA: vertex of the solid's `verticesList`; released with the solid.
            _PolyhedralBoundedSolidVertex nearestRef = null;
            double best = reach;
            for ( j = 0; j < vertices.get(A).size(); j++ ) {
                /// ARENA: vertex of the solid's `verticesList`; released with the solid.
                _PolyhedralBoundedSolidVertex otherRef = vertices.get(A).get(j);
                if ( !boxesTouch(vRef.getPosition(), vRef.getPosition(), otherRef.getPosition(),
                         otherRef.getPosition()) || !isFree(otherRef) ) {
                    continue;
                }
                double distance = vRef.getPosition().subtract(otherRef.getPosition())
                    .length();
                if ( distance <= best ) {
                    best = distance;
                    nearestRef = otherRef;
                }
            }
            if ( nearestRef != null ) {
                join(B, vRef, nearestRef);
            }
        }
    }

    private void joinVerticesWithEdges(int solid)
    {
        ArrayList<_PolyhedralBoundedSolidEdge> others = edges.get(1 - solid);
        int i;
        int j;

        for ( i = 0; i < vertices.get(solid).size(); i++ ) {
            /// ARENA: vertex of the solid's `verticesList`; released with the solid.
            _PolyhedralBoundedSolidVertex vRef = vertices.get(solid).get(i);
            /// ARENA: edge of the solid's `edgesList`; released with the solid.
            _PolyhedralBoundedSolidEdge nearestRef = null;
            double best = reach;
            if ( !isFree(vRef) ) {
                continue;
            }
            for ( j = 0; j < others.size(); j++ ) {
                /// ARENA: edge of the solid's `edgesList`; released with the solid.
                _PolyhedralBoundedSolidEdge eRef = others.get(j);
                Vector3Dd p = start(eRef).getPosition();
                Vector3Dd q = end(eRef).getPosition();
                if ( !boxesTouch(vRef.getPosition(), vRef.getPosition(), p, q) ) {
                    continue;
                }
                Vector3Dd along = q.subtract(p);
                double t = vRef.getPosition().subtract(p).dotProduct(along) /
                    along.dotProduct(along);
                if ( !(t > 0.0 && t < 1.0) ) {
                    continue;
                }
                double distance = p.add(along.multiply(t)).subtract(
                    vRef.getPosition()).length();
                if ( distance <= best ) {
                    best = distance;
                    nearestRef = eRef;
                }
            }
            if ( nearestRef != null ) {
                join(solid, vRef, divide(1 - solid, nearestRef, vRef.getPosition()));
            }
        }
    }

    private void joinVerticesWithFaces(int solid)
    {
        /// BORROW: element of `solidsRef`; valid in this method.
        PolyhedralBoundedSolid otherRef = solidsRef[1 - solid];
        PolyhedralBoundedSolidFaceGeometry[] faces =
            PolyhedralBoundedSolidFaceGeometry.of(otherRef);
        int i;
        int j;

        for ( i = 0; i < vertices.get(solid).size(); i++ ) {
            /// ARENA: vertex of the solid's `verticesList`; released with the solid.
            _PolyhedralBoundedSolidVertex vRef = vertices.get(solid).get(i);
            int nearest = -1;
            double best = reach;
            if ( !isFree(vRef) ) {
                continue;
            }
            for ( j = 0; j < faces.length; j++ ) {
                /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this
                /// method.
                InfinitePlane planeRef = faces[j].getPlane();
                if ( planeRef == null ||
                     Math.abs(planeRef.pointDistance(vRef.getPosition())) > best ||
                     !isInside(otherRef.getPolygonsList().get(j), faces[j],
                         planeRef.projectPoint(vRef.getPosition())) ) {
                    continue;
                }
                best = Math.abs(planeRef.pointDistance(vRef.getPosition()));
                nearest = j;
            }
            if ( nearest >= 0 ) {
                vRef.setPosition(faces[nearest].getPlane().projectPoint(
                    vRef.getPosition()));
                join(solid, vRef, otherRef.getPolygonsList().get(nearest));
            }
        }
    }

    /// BORROW: `faceRef`, `geometryRef`: valid during the call.
    private boolean isInside(_PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidFaceGeometry geometryRef, Vector3Dd point)
    {
        return !geometryRef.projectionExcludes(point,
                numericContext.epsilon()) &&
            faceRef.testPointInside(point, numericContext.epsilon(),
                geometryRef.getPlane()) != Geometry.OUTSIDE;
    }

    //= Edges ===============================================================

    private void joinEdgesWithEdges()
    {
        int i;
        int j;

        for ( i = 0; i < edges.get(A).size(); i++ ) {
            for ( j = 0; j < edges.get(B).size(); j++ ) {
                /// ARENA: edge of the solid's `edgesList`; released with the solid.
                _PolyhedralBoundedSolidEdge aRef = edges.get(A).get(i);
                /// ARENA: edge of the solid's `edgesList`; released with the solid.
                _PolyhedralBoundedSolidEdge bRef = edges.get(B).get(j);
                if ( boxesTouch(start(aRef).getPosition(), end(aRef).getPosition(),
                         start(bRef).getPosition(), end(bRef).getPosition()) ) {
                    joinEdges(aRef, bRef);
                }
            }
        }
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    private void joinEdges(_PolyhedralBoundedSolidEdge aRef,
        _PolyhedralBoundedSolidEdge bRef)
    {
        if ( shareContact(aRef, bRef) ) {
            return;
        }
        Vector3Dd p = start(aRef).getPosition();
        Vector3Dd q = start(bRef).getPosition();
        Vector3Dd alongA = end(aRef).getPosition().subtract(p);
        Vector3Dd alongB = end(bRef).getPosition().subtract(q);
        Vector3Dd normal = alongA.crossProduct(alongB);
        double area = normal.dotProduct(normal);

        if ( area <= 0.0 ) {
            return;
        }
        Vector3Dd between = q.subtract(p);
        double s = between.crossProduct(alongB).dotProduct(normal) / area;
        double t = between.crossProduct(alongA).dotProduct(normal) / area;
        if ( !(s > 0.0 && s < 1.0 && t > 0.0 && t < 1.0) ||
             Math.abs(between.dotProduct(normal)) > reach *
                 Math.sqrt(area) ) {
            return;
        }
        Vector3Dd position = p.add(alongA.multiply(s)).add(
            q.add(alongB.multiply(t))).multiply(0.5);
        join(A, divide(A, aRef, position), divide(B, bRef, position));
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    private boolean shareContact(_PolyhedralBoundedSolidEdge aRef,
        _PolyhedralBoundedSolidEdge bRef)
    {
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex firstRef = vertexContacts.get(start(aRef));
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex secondRef = vertexContacts.get(end(aRef));

        return firstRef != null && (firstRef == start(bRef) || firstRef == end(bRef)) ||
            secondRef != null && (secondRef == start(bRef) || secondRef == end(bRef));
    }

    private void joinEdgesWithFaces(int solid)
    {
        /// BORROW: element of `solidsRef`; valid in this method.
        PolyhedralBoundedSolid otherRef = solidsRef[1 - solid];
        PolyhedralBoundedSolidFaceGeometry[] faces =
            PolyhedralBoundedSolidFaceGeometry.of(otherRef);
        int i;
        int j;

        for ( i = 0; i < edges.get(solid).size(); i++ ) {
            /// ARENA: edge of the solid's `edgesList`; released with the solid.
            _PolyhedralBoundedSolidEdge eRef = edges.get(solid).get(i);
            for ( j = 0; j < faces.length; j++ ) {
                if ( faces[j].getPlane() != null &&
                     !faces[j].segmentSeparatedFrom(start(eRef).getPosition(),
                         end(eRef).getPosition(), reach) ) {
                    joinEdgeWithFace(solid, eRef,
                        otherRef.getPolygonsList().get(j), faces[j]);
                }
            }
        }
    }

    /// BORROW: `eRef`, `geometryRef`: valid during the call.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private void joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge eRef,
        _PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidFaceGeometry geometryRef)
    {
        Vector3Dd p = start(eRef).getPosition();
        Vector3Dd q = end(eRef).getPosition();
        double before = geometryRef.getPlane().pointDistance(p);
        double after = geometryRef.getPlane().pointDistance(q);

        if ( !(before < 0.0 && after > 0.0 || before > 0.0 && after < 0.0) ||
             touches(start(eRef), faceRef) || touches(end(eRef), faceRef) ) {
            return;
        }
        Vector3Dd position = p.add(q.subtract(p).multiply(
            before / (before - after)));
        if ( isInside(faceRef, geometryRef, position) ) {
            join(solid, divide(solid, eRef, position), faceRef);
        }
    }
}
