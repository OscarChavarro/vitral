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
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Neighborhood of a point of the boundary of a solid ([MANT1988] Sec. 14.5 and
15.6): the sectors of the faces around a vertex, or the whole turn of a face
around a point of its interior.

<p>The neighborhood of a vertex is walked as `he.mirrorHalfEdge().next()`
does: sector `i` is the corner of the face of `spokes[i]` at the vertex, and
spoke `i` comes after it. Seen from outside the solid the walk is clockwise.
A sector is measured counterclockwise from its own spoke: its angle is the
one to the previous spoke, up to a whole turn, so wide corners need no
division. A point inside a face has one sector of a whole turn and no
spokes.</p>
*/
final class _SetOperationNeighborhood
{
    private final Vector3Dd position;

    /** The face, for a point inside it; null for a vertex. */
    private final _PolyhedralBoundedSolidFace face;

    /** Half-edges that start at the vertex, in walking order. */
    private final ArrayList<_PolyhedralBoundedSolidHalfEdge> spokes =
        new ArrayList<_PolyhedralBoundedSolidHalfEdge>();

    /** From the vertex to the other end of each spoke (not normalized). */
    private final ArrayList<Vector3Dd> spokeVectors = new ArrayList<Vector3Dd>();

    /** Unit outward normal of each sector. */
    private final ArrayList<Vector3Dd> normals = new ArrayList<Vector3Dd>();

    /** Unit direction from which each sector is measured, and its angle. */
    private final ArrayList<Vector3Dd> references =
        new ArrayList<Vector3Dd>();
    private final ArrayList<Double> angles = new ArrayList<Double>();

    /** Neighborhood of a vertex. */
    _SetOperationNeighborhood(_PolyhedralBoundedSolidVertex vertex,
        IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd> faceNormals)
    {
        _PolyhedralBoundedSolidHalfEdge he = vertex.getEmanatingHalfEdge();
        int i;

        position = vertex.getPosition();
        face = null;
        do {
            spokes.add(he);
            spokeVectors.add(vectorOf(he));
            normals.add(unitNormal(he.getParentLoop().getParentFace(), faceNormals));
            he = he.mirrorHalfEdge().next();
        } while ( he != vertex.getEmanatingHalfEdge() );

        for ( i = 0; i < spokes.size(); i++ ) {
            Vector3Dd own = onPlane(spokeVectors.get(i), normals.get(i));
            Vector3Dd previous = spokeVectors.get(previousSpoke(i));
            references.add(own);
            double angle = angleFrom(own, normals.get(i), previous);
            angles.add(Double.valueOf(angle > 0.0 ? angle : 2.0 * Math.PI));
        }
    }

    /** Neighborhood of a point inside a face. */
    _SetOperationNeighborhood(_PolyhedralBoundedSolidFace face,
        Vector3Dd position,
        IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd> faceNormals)
    {
        Vector3Dd normal = unitNormal(face, faceNormals);
        Vector3Dd axis = Math.abs(normal.x()) < 0.7 ?
            new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);

        this.position = position;
        this.face = face;
        normals.add(normal);
        references.add(onPlane(axis, normal));
        angles.add(Double.valueOf(2.0 * Math.PI));
    }

    /** From the start of the half-edge to its end. */
    static Vector3Dd vectorOf(_PolyhedralBoundedSolidHalfEdge he)
    {
        return he.next().getStartingVertex().getPosition().subtract(
            he.getStartingVertex().getPosition());
    }

    private static Vector3Dd unitNormal(_PolyhedralBoundedSolidFace face,
        IdentityHashMap<_PolyhedralBoundedSolidFace, Vector3Dd> faceNormals)
    {
        Vector3Dd normal = faceNormals.get(face);

        if ( normal == null ) {
            InfinitePlane plane = face.getContainingPlane();
            if ( plane == null ) {
                throw new SolidOperationFailedException(
                    "Boolean operation found face " + face.getId() +
                    " without a plane at a contact point");
            }
            normal = new Vector3Dd(plane.getNormal()).normalized();
            faceNormals.put(face, normal);
        }
        return normal;
    }

    private static Vector3Dd onPlane(Vector3Dd v, Vector3Dd normal)
    {
        return v.subtract(normal.multiply(v.dotProduct(normal))).normalized();
    }

    /** Counterclockwise angle about `normal`, in [0, 2 pi). */
    private static double angleFrom(Vector3Dd reference, Vector3Dd normal,
        Vector3Dd v)
    {
        double angle = Math.atan2(
            normal.crossProduct(reference).dotProduct(v),
            reference.dotProduct(v));

        return angle < 0.0 ? angle + 2.0 * Math.PI : angle;
    }

    int numberOfSectors()
    {
        return normals.size();
    }

    int previousSpoke(int i)
    {
        return i == 0 ? spokes.size() - 1 : i - 1;
    }

    int nextSector(int i)
    {
        return i == normals.size() - 1 ? 0 : i + 1;
    }

    _PolyhedralBoundedSolidFace faceOfSector(int i)
    {
        return face != null ? face : spokes.get(i).getParentLoop().getParentFace();
    }

    _PolyhedralBoundedSolidVertex spokeEnd(int i)
    {
        return spokes.get(i).next().getStartingVertex();
    }

    double angleOfSector(int sector)
    {
        return angles.get(sector).doubleValue();
    }

    /** Angle of `direction` in the sector, as it is measured. */
    double angleInSector(int sector, Vector3Dd direction)
    {
        return angleFrom(references.get(sector), normals.get(sector),
            direction);
    }

    /**
    True when a direction that lies on the plane of the sector and along
    none of its spokes is inside the sector.
    */
    boolean sectorContains(int sector, Vector3Dd direction)
    {
        double angle = angleInSector(sector, direction);

        return face != null ||
            (angle > 0.0 && angle < angles.get(sector).doubleValue());
    }

    /** Unit direction at a fraction of the angle of the sector. */
    Vector3Dd directionInSector(int sector, double fraction)
    {
        Vector3Dd u = references.get(sector);
        Vector3Dd v = normals.get(sector).crossProduct(u);
        double angle = fraction * angles.get(sector).doubleValue();

        return u.multiply(Math.cos(angle)).add(v.multiply(Math.sin(angle)));
    }

    /**
    True when `direction`, which is not on the surface of this
    neighborhood, points into the solid. The arc from the direction to a
    point inside a sector is followed up to the first sector it meets; the
    side from which it gets there is the answer.
    */
    boolean pointsInside(Vector3Dd direction)
    {
        int i;
        int j;

        if ( face != null ) {
            return direction.dotProduct(normals.get(0)) < 0.0;
        }
        double bestMargin = -1.0;
        boolean inside = false;
        for ( i = 0; i < normals.size(); i++ ) {
            Vector3Dd target = directionInSector(i, 0.4142);
            Vector3Dd arc = direction.crossProduct(target);
            if ( arc.length() < 1.0e-6 ) {
                continue;
            }
            arc = arc.normalized();
            double nearest = angleFrom(direction, arc, target);
            double margin = Math.abs(direction.dotProduct(normals.get(i)));
            boolean answer = direction.dotProduct(normals.get(i)) < 0.0;
            for ( j = 0; j < normals.size(); j++ ) {
                Vector3Dd hit = arc.crossProduct(normals.get(j));
                if ( j == i || hit.length() < 1.0e-9 ) {
                    continue;
                }
                hit = hit.normalized();
                double t = angleFrom(direction, arc, hit);
                if ( t > Math.PI ) {
                    hit = hit.multiply(-1.0);
                    t = t - Math.PI;
                }
                if ( t >= nearest || !sectorContains(j, hit) ) {
                    continue;
                }
                nearest = t;
                margin = Math.min(Math.abs(
                        direction.dotProduct(normals.get(j))),
                    distanceToSpokes(hit));
                answer = direction.dotProduct(normals.get(j)) < 0.0;
            }
            if ( margin > bestMargin ) {
                bestMargin = margin;
                inside = answer;
            }
        }
        return inside;
    }

    private double distanceToSpokes(Vector3Dd direction)
    {
        double best = 2.0;
        int i;

        for ( i = 0; i < spokeVectors.size(); i++ ) {
            best = Math.min(best, Vector3Dd.distance(direction,
                new Vector3Dd(spokeVectors.get(i)).normalized()));
        }
        return best;
    }

    public Vector3Dd getPosition()
    {
        return position;
    }

    public _PolyhedralBoundedSolidFace getFace()
    {
        return face;
    }

    public ArrayList<_PolyhedralBoundedSolidHalfEdge> getSpokes()
    {
        return spokes;
    }

    public ArrayList<Vector3Dd> getSpokeVectors()
    {
        return spokeVectors;
    }

    public ArrayList<Vector3Dd> getNormals()
    {
        return normals;
    }
}
