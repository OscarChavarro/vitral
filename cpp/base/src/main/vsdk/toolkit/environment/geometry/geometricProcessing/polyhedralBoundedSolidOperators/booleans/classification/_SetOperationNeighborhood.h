//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#ifndef ___SET_OPERATION_NEIGHBORHOOD__
#define ___SET_OPERATION_NEIGHBORHOOD__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidHalfEdge;
class _PolyhedralBoundedSolidVertex;

/**
Neighborhood of a point of the boundary of a solid ([MANT1988] Sec. 14.5 and
15.6): the sectors of the faces around a vertex, or the whole turn of a face
around a point of its interior.

The neighborhood of a vertex is walked as `he->mirrorHalfEdge()->next()`
does: sector `i` is the corner of the face of `spokes[i]` at the vertex, and
spoke `i` comes after it. Seen from outside the solid the walk is clockwise.
A sector is measured counterclockwise from its own spoke: its angle is the
one to the previous spoke, up to a whole turn, so wide corners need no
division. A point inside a face has one sector of a whole turn and no
spokes.
*/
class _SetOperationNeighborhood {
public:
    typedef java::HashMap<_PolyhedralBoundedSolidFace*, Vector3Dd> FaceNormals;

private:
    Vector3Dd position;

    /** The face, for a point inside it; null for a vertex. */
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceRef;

    /** Half-edges that start at the vertex, in walking order. */
    /// ARENA: half-edges of the operand solid; deleted with that solid.
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> spokes;

    /** From the vertex to the other end of each spoke (not normalized). */
    java::ArrayList<Vector3Dd> spokeVectors;

    /** Unit outward normal of each sector. */
    java::ArrayList<Vector3Dd> normals;

public:

    /** Neighborhood of a vertex. */
    /// BORROW: `vertexRef`: valid during the call; never deleted here.
    _SetOperationNeighborhood(_PolyhedralBoundedSolidVertex* vertexRef,
        FaceNormals& faceNormals);

    /** Neighborhood of a point inside a face. */
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    _SetOperationNeighborhood(_PolyhedralBoundedSolidFace* faceRef,
        const Vector3Dd& position, FaceNormals& faceNormals);

    /** From the start of the half-edge to its end. */
    /// BORROW: `heRef`: valid during the call; never deleted here.
    static Vector3Dd vectorOf(_PolyhedralBoundedSolidHalfEdge* heRef);

    int numberOfSectors() const;
    int previousSpoke(int i) const;
    int nextSector(int i) const;
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceOfSector(int i) const;
    /// ARENA (return): vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* spokeEnd(int i) const;
    double angleOfSector(int sector) const;

    /** Angle of `direction` in the sector, as it is measured. */
    double angleInSector(int sector, const Vector3Dd& direction) const;

    /**
    True when a direction that lies on the plane of the sector and along
    none of its spokes is inside the sector.
    */
    bool sectorContains(int sector, const Vector3Dd& direction) const;

    /** Unit direction at a fraction of the angle of the sector. */
    Vector3Dd directionInSector(int sector, double fraction) const;

    /**
    True when `direction`, which is not on the surface of this
    neighborhood, points into the solid. The arc from the direction to a
    point inside a sector is followed up to the first sector it meets; the
    side from which it gets there is the answer.
    */
    bool pointsInside(const Vector3Dd& direction) const;

private:
    /** Unit direction from which each sector is measured, and its angle. */
    java::ArrayList<Vector3Dd> references;
    java::ArrayList<double> angles;

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; deleted with the solid.
    static Vector3Dd unitNormal(_PolyhedralBoundedSolidFace* faceRef,
        FaceNormals& faceNormals);
    static Vector3Dd onPlane(const Vector3Dd& v, const Vector3Dd& normal);
    static double angleFrom(const Vector3Dd& reference,
        const Vector3Dd& normal, const Vector3Dd& v);
    double distanceToSpokes(const Vector3Dd& direction) const;

public:
    const Vector3Dd &getPosition() const { return position; }
    /// ARENA (return): face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace *getFace() const { return faceRef; }
    const java::ArrayList<_PolyhedralBoundedSolidHalfEdge *> &getSpokes() const { return spokes; }
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge *> &getSpokes() { return spokes; }
    const java::ArrayList<Vector3Dd> &getSpokeVectors() const { return spokeVectors; }
    java::ArrayList<Vector3Dd> &getSpokeVectors() { return spokeVectors; }
    const java::ArrayList<Vector3Dd> &getNormals() const { return normals; }
    java::ArrayList<Vector3Dd> &getNormals() { return normals; }
};

#endif
