//= References:                                                             =
//= [BAER2005] Baerentzen, J. Andreas and Aanaes, Henrik. "Signed Distance  =
//=     Computation Using the Angle Weighted Pseudonormal", IEEE            =
//=     Transactions on Visualization and Computer Graphics 11(3), 2005.    =
//=     PDF: doc/references/[BAER2005]_*.pdf                                =

#ifndef __POLYHEDRAL_DISTANCE_FIELD__
#define __POLYHEDRAL_DISTANCE_FIELD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"

class PolyhedralBoundedSolid;

/**
Signed distance of a polyhedral solid: the distance to its nearest point, with
the sign of the side given by the angle weighted pseudonormal of that point
([BAER2005], equations 3 and 5). In a face it is the normal of the face; in an
edge, the sum of those of its faces; and in a vertex, the sum of those of its
faces multiplied by their angles there. No other mean of the normals gives the
right side of every point.

Departures from the paper:
- The faces are polygons, with holes, and not triangles. The pseudonormal does
  not change with the triangulation (section 2.1), so the angle of a polygon is
  the sum of those of its triangles.
- The hierarchy has boxes aligned with the axes, visited from the nearest one,
  and not the oriented boxes and the queue of section 4.
- The vertices with the same position are one, so the pseudonormal also has the
  faces of the other parts of the solid that touch it there.

It is a copy of the faces: it does not change with the solid, and several
threads can read it.
*/
class PolyhedralDistanceField {
  public:
    /** A corner of a face, with the edge from it to the next one */
    struct Corner {
        Vector3Dd position;
        int next;
        int vertex; // The same for all the corners in a position
        Vector3Dd edgeNormal; // Pseudonormals, not normalized
        Vector3Dd vertexNormal;
    };

    struct Face {
        int first; // Its corners, of all its loops
        int end;
        Vector3Dd normal; // Unit and outwards; zero if the face has no area
    };

  private:
    /** An edge of a face, from the vertex `low` to `high` or back */
    struct EdgeUse {
        int low;
        int high;
        int corner;
        int face;
        int direction;
    };

    struct Nearest {
        double squaredDistance;
        double side; // Its sign is that of the distance
    };

    java::ArrayList<Corner> corners;
    java::ArrayList<Face> faces;
    BinnedSahHierarchy hierarchy;
    double size; // Greatest distance from the first corner to other
    bool turned; // The loops were seen counterclockwise from inside
    bool closed;
    bool convex;

    static void collect(PolyhedralBoundedSolid& solid, java::ArrayList<Corner>& outCorners,
        java::ArrayList<Face>& outFaces);
    void joinVertices();
    bool orientFaces();
    bool joinEdges();
    void weightVertices();
    double angleAt(int corner, const Vector3Dd& normal, const java::ArrayList<int>& previous) const;
    bool computeConvexity() const;
    void buildHierarchy();
    double squaredDistanceToBox(const Vector3Dd& point, int node) const;
    void measure(const Vector3Dd& point, const Face& face, Nearest& inoutNearest) const;
    bool projectsInside(const Vector3Dd& point, const Face& face) const;

  public:
    /// BORROW: `solid`: valid during the call; it is only read.
    explicit PolyhedralDistanceField(PolyhedralBoundedSolid& solid);

    /** @return true if this is the distance of the solid as it is now */
    /// BORROW: `solid`: valid during the call; it is only read.
    bool describes(PolyhedralBoundedSolid& solid) const;

    /** @return true if the faces enclose a volume: if not, there is no distance */
    bool isClosed() const { return closed; }

    const java::ArrayList<Corner>& getCorners() const { return corners; }
    const java::ArrayList<Face>& getFaces() const { return faces; }
    /** @return the tree over the boxes of the faces */
    const BinnedSahHierarchy& getHierarchy() const { return hierarchy; }

    /** @return true if the solid is known to be convex */
    bool isConvex() const { return convex; }

    /** @return the exact distance to the surface, negative inside; NaN if it is not closed */
    double signedDistance(const Vector3Dd& point) const;

    /**
    @return the outward normal of the face at a point of the surface; at an
    edge, that of the face that a ray in the given direction crosses less
    tangentially
    */
    Vector3Dd normalAt(const Vector3Dd& point, const Vector3Dd& direction) const;
};

#endif
