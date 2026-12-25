//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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

    private final PolyhedralBoundedSolid[] solids;
    private final double reach;
    private final GenerationResult result = new GenerationResult();

    /** Vertex or face of the other solid that each vertex touches. */
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidVertex> vertexContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidVertex>();
    private final IdentityHashMap<_PolyhedralBoundedSolidVertex,
        _PolyhedralBoundedSolidFace> faceContacts =
            new IdentityHashMap<_PolyhedralBoundedSolidVertex,
                _PolyhedralBoundedSolidFace>();

    /** Elements of each solid that are in the box of the other one. */
    private final ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>>
        vertices = new ArrayList<ArrayList<_PolyhedralBoundedSolidVertex>>();
    private final ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>> edges =
        new ArrayList<ArrayList<_PolyhedralBoundedSolidEdge>>();

    private _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid a,
        PolyhedralBoundedSolid b, double reach)
    {
        solids = new PolyhedralBoundedSolid[] { a, b };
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

    static GenerationResult setOpGenerate(PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB, double reachFactor)
    {
        _PolyhedralBoundedSolidSetIntersector intersector =
            new _PolyhedralBoundedSolidSetIntersector(inSolidA, inSolidB,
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
        Vector3Dd[][] boxes = { box(solids[A]), box(solids[B]) };
        int k;
        int i;

        for ( k = 0; k < 2; k++ ) {
            ArrayList<_PolyhedralBoundedSolidVertex> nearVertices =
                new ArrayList<_PolyhedralBoundedSolidVertex>();
            ArrayList<_PolyhedralBoundedSolidEdge> nearEdges =
                new ArrayList<_PolyhedralBoundedSolidEdge>();
            Vector3Dd[] box = boxes[1 - k];

            for ( i = 0; i < solids[k].getVerticesList().size(); i++ ) {
                _PolyhedralBoundedSolidVertex v =
                    solids[k].getVerticesList().get(i);
                if ( boxesTouch(v.getPosition(), v.getPosition(), box[0], box[1]) ) {
                    nearVertices.add(v);
                }
            }
            for ( i = 0; i < solids[k].getEdgesList().size(); i++ ) {
                _PolyhedralBoundedSolidEdge e =
                    solids[k].getEdgesList().get(i);
                if ( boxesTouch(start(e).getPosition(), end(e).getPosition(), box[0],
                         box[1]) ) {
                    nearEdges.add(e);
                }
            }
            vertices.add(nearVertices);
            edges.add(nearEdges);
        }
    }

    private static Vector3Dd[] box(PolyhedralBoundedSolid solid)
    {
        double[] minMax = solid.getMinMax();

        return new Vector3Dd[] {
            new Vector3Dd(minMax[0], minMax[1], minMax[2]),
            new Vector3Dd(minMax[3], minMax[4], minMax[5])
        };
    }

    private static _PolyhedralBoundedSolidVertex start(
        _PolyhedralBoundedSolidEdge e)
    {
        return e.getRightHalf().getStartingVertex();
    }

    private static _PolyhedralBoundedSolidVertex end(
        _PolyhedralBoundedSolidEdge e)
    {
        return e.getLeftHalf().getStartingVertex();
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

    private boolean isFree(_PolyhedralBoundedSolidVertex v)
    {
        return !vertexContacts.containsKey(v) && !faceContacts.containsKey(v);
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

    /** Puts the vertex of `solid` at the position of the other one. */
    private void join(int solid, _PolyhedralBoundedSolidVertex v,
        _PolyhedralBoundedSolidVertex other)
    {
        _PolyhedralBoundedSolidSetOperatorVertexVertex contact =
            new _PolyhedralBoundedSolidSetOperatorVertexVertex();

        contact.setVa(solid == A ? v : other);
        contact.setVb(solid == A ? other : v);
        v.setPosition(other.getPosition());
        vertexContacts.put(v, other);
        vertexContacts.put(other, v);
        result.sonvv.add(contact);
    }

    private void join(int solid, _PolyhedralBoundedSolidVertex v,
        _PolyhedralBoundedSolidFace face)
    {
        _PolyhedralBoundedSolidSetOperatorVertexFace contact =
            new _PolyhedralBoundedSolidSetOperatorVertexFace();

        contact.setV(v);
        contact.setF(face);
        faceContacts.put(v, face);
        (solid == A ? result.sonva : result.sonvb).add(contact);
    }

    /** Divides the edge; the part after `position` is a new edge. */
    private _PolyhedralBoundedSolidVertex divide(int solid,
        _PolyhedralBoundedSolidEdge e, Vector3Dd position)
    {
        int id = idNamespace != null ?
            idNamespace.nextVertexId(solids[solid], solids[1 - solid]) :
            Math.max(solids[A].getMaxVertexId(), solids[B].getMaxVertexId()) +
                1;

        PolyhedralBoundedSolidEulerOperators.lmev(solids[solid], e.getRightHalf(),
            e.getLeftHalf().next(), id, position);
        edges.get(solid).add(e.getRightHalf().previous().getParentEdge());
        return e.getRightHalf().getStartingVertex();
    }

    //= Vertices ============================================================

    private void joinVerticesWithVertices()
    {
        int i;
        int j;

        for ( i = 0; i < vertices.get(B).size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = vertices.get(B).get(i);
            _PolyhedralBoundedSolidVertex nearest = null;
            double best = reach;
            for ( j = 0; j < vertices.get(A).size(); j++ ) {
                _PolyhedralBoundedSolidVertex other = vertices.get(A).get(j);
                if ( !boxesTouch(v.getPosition(), v.getPosition(), other.getPosition(),
                         other.getPosition()) || !isFree(other) ) {
                    continue;
                }
                double distance = v.getPosition().subtract(other.getPosition())
                    .length();
                if ( distance <= best ) {
                    best = distance;
                    nearest = other;
                }
            }
            if ( nearest != null ) {
                join(B, v, nearest);
            }
        }
    }

    private void joinVerticesWithEdges(int solid)
    {
        ArrayList<_PolyhedralBoundedSolidEdge> others = edges.get(1 - solid);
        int i;
        int j;

        for ( i = 0; i < vertices.get(solid).size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = vertices.get(solid).get(i);
            _PolyhedralBoundedSolidEdge nearest = null;
            double best = reach;
            if ( !isFree(v) ) {
                continue;
            }
            for ( j = 0; j < others.size(); j++ ) {
                _PolyhedralBoundedSolidEdge e = others.get(j);
                Vector3Dd p = start(e).getPosition();
                Vector3Dd q = end(e).getPosition();
                if ( !boxesTouch(v.getPosition(), v.getPosition(), p, q) ) {
                    continue;
                }
                Vector3Dd along = q.subtract(p);
                double t = v.getPosition().subtract(p).dotProduct(along) /
                    along.dotProduct(along);
                if ( !(t > 0.0 && t < 1.0) ) {
                    continue;
                }
                double distance = p.add(along.multiply(t)).subtract(
                    v.getPosition()).length();
                if ( distance <= best ) {
                    best = distance;
                    nearest = e;
                }
            }
            if ( nearest != null ) {
                join(solid, v, divide(1 - solid, nearest, v.getPosition()));
            }
        }
    }

    private void joinVerticesWithFaces(int solid)
    {
        PolyhedralBoundedSolid other = solids[1 - solid];
        PolyhedralBoundedSolidFaceGeometry[] faces =
            PolyhedralBoundedSolidFaceGeometry.of(other);
        int i;
        int j;

        for ( i = 0; i < vertices.get(solid).size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = vertices.get(solid).get(i);
            int nearest = -1;
            double best = reach;
            if ( !isFree(v) ) {
                continue;
            }
            for ( j = 0; j < faces.length; j++ ) {
                InfinitePlane plane = faces[j].getPlane();
                if ( plane == null ||
                     Math.abs(plane.pointDistance(v.getPosition())) > best ||
                     !isInside(other.getPolygonsList().get(j), faces[j],
                         plane.projectPoint(v.getPosition())) ) {
                    continue;
                }
                best = Math.abs(plane.pointDistance(v.getPosition()));
                nearest = j;
            }
            if ( nearest >= 0 ) {
                v.setPosition(faces[nearest].getPlane().projectPoint(
                    v.getPosition()));
                join(solid, v, other.getPolygonsList().get(nearest));
            }
        }
    }

    private boolean isInside(_PolyhedralBoundedSolidFace face,
        PolyhedralBoundedSolidFaceGeometry geometry, Vector3Dd point)
    {
        return !geometry.projectionExcludes(point,
                numericContext.epsilon()) &&
            face.testPointInside(point, numericContext.epsilon(),
                geometry.getPlane()) != Geometry.OUTSIDE;
    }

    //= Edges ===============================================================

    private void joinEdgesWithEdges()
    {
        int i;
        int j;

        for ( i = 0; i < edges.get(A).size(); i++ ) {
            for ( j = 0; j < edges.get(B).size(); j++ ) {
                _PolyhedralBoundedSolidEdge a = edges.get(A).get(i);
                _PolyhedralBoundedSolidEdge b = edges.get(B).get(j);
                if ( boxesTouch(start(a).getPosition(), end(a).getPosition(),
                         start(b).getPosition(), end(b).getPosition()) ) {
                    joinEdges(a, b);
                }
            }
        }
    }

    private void joinEdges(_PolyhedralBoundedSolidEdge a,
        _PolyhedralBoundedSolidEdge b)
    {
        if ( shareContact(a, b) ) {
            return;
        }
        Vector3Dd p = start(a).getPosition();
        Vector3Dd q = start(b).getPosition();
        Vector3Dd alongA = end(a).getPosition().subtract(p);
        Vector3Dd alongB = end(b).getPosition().subtract(q);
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
        join(A, divide(A, a, position), divide(B, b, position));
    }

    private boolean shareContact(_PolyhedralBoundedSolidEdge a,
        _PolyhedralBoundedSolidEdge b)
    {
        _PolyhedralBoundedSolidVertex first = vertexContacts.get(start(a));
        _PolyhedralBoundedSolidVertex second = vertexContacts.get(end(a));

        return first != null && (first == start(b) || first == end(b)) ||
            second != null && (second == start(b) || second == end(b));
    }

    private void joinEdgesWithFaces(int solid)
    {
        PolyhedralBoundedSolid other = solids[1 - solid];
        PolyhedralBoundedSolidFaceGeometry[] faces =
            PolyhedralBoundedSolidFaceGeometry.of(other);
        int i;
        int j;

        for ( i = 0; i < edges.get(solid).size(); i++ ) {
            _PolyhedralBoundedSolidEdge e = edges.get(solid).get(i);
            for ( j = 0; j < faces.length; j++ ) {
                if ( faces[j].getPlane() != null &&
                     !faces[j].segmentSeparatedFrom(start(e).getPosition(),
                         end(e).getPosition(), reach) ) {
                    joinEdgeWithFace(solid, e,
                        other.getPolygonsList().get(j), faces[j]);
                }
            }
        }
    }

    private void joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge e,
        _PolyhedralBoundedSolidFace face,
        PolyhedralBoundedSolidFaceGeometry geometry)
    {
        Vector3Dd p = start(e).getPosition();
        Vector3Dd q = end(e).getPosition();
        double before = geometry.getPlane().pointDistance(p);
        double after = geometry.getPlane().pointDistance(q);

        if ( !(before < 0.0 && after > 0.0 || before > 0.0 && after < 0.0) ||
             touches(start(e), face) || touches(end(e), face) ) {
            return;
        }
        Vector3Dd position = p.add(q.subtract(p).multiply(
            before / (before - after)));
        if ( isInside(face, geometry, position) ) {
            join(solid, divide(solid, e, position), face);
        }
    }
}
