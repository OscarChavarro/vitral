#ifndef __WRL_GEOMETRY_NODE_IMPORTER__
#define __WRL_GEOMETRY_NODE_IMPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
class Geometry;
class Vector3Dd;
class WrlNode;

/**
Converts the geometry nodes of VRML 97 that have no VITRAL primitive to the
VITRAL geometry that keeps them as they are. Package-internal helper of
`WrlSceneImporter`; each method adds to `losses` what it leaves out.

`IndexedFaceSet` (6.23) becomes a mesh, without splitting its faces into
triangles:
  - all faces triangles: a `TriangleMesh`;
  - all faces quadrilaterals: a `QuadMesh`;
  - otherwise a `PolygonMesh`, which also keeps `convex`, `solid` and
    `creaseAngle`.

Faces are read from `coordIndex`, ended by -1 (the last one may not be).
`ccw FALSE` reverses them, so VITRAL's faces are always counterclockwise seen
from their front. Faces with fewer than 3 vertices or indexes out of range
are dropped and reported.

Normals, colors and texture coordinates are taken per vertex or per face, as
`normalPerVertex`, `colorPerVertex` and their index fields say. A VITRAL
vertex has one value of each, so a point of the file whose corners have
different values is split in several vertices; the first one keeps the
index of the point and the others are added at the end. Without splits the
mesh has exactly the points of the file, used or not, in their order.

`ElevationGrid` (6.17) becomes an `ElevationGridSurface` and `Extrusion`
(6.18) an `ExtrusionSurface`, with all their fields.

`IndexedLineSet` (6.24) becomes a `PolylineSet` and `PointSet` (6.36) a
`PointCloud`. Their colors are read as the faces' (a polyline takes the
place of a face), splitting points as needed. VRML lines and points have
no thickness; for ray queries they take a pick radius of
`PICK_RADIUS_FRACTION` of the diagonal of their points' bounding box (or
that many units when the points are all at one place).
*/
class _WrlGeometryNodeImporter {
public:
    /**
    @param lossesRef where to add what the conversion leaves out
    @return the mesh, owned by the caller, or nullptr when the node has no
    valid face
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Geometry *importFaceSet(const WrlNode *nodeRef, java::ArrayList<java::String> *lossesRef);

    /**
    @return the surface, owned by the caller, or nullptr when the sizes of
    its fields do not match the grid
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Geometry *importElevationGrid(const WrlNode *nodeRef, java::ArrayList<java::String> *lossesRef);

    /** @return the surface, owned by the caller */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Geometry *importExtrusion(const WrlNode *nodeRef, java::ArrayList<java::String> *lossesRef);

    /**
    @return the polylines, owned by the caller, or nullptr when the node
    has no valid polyline
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Geometry *importLineSet(const WrlNode *nodeRef, java::ArrayList<java::String> *lossesRef);

    /**
    @return the points, owned by the caller, or nullptr when the node has
    no points
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Geometry *importPointSet(const WrlNode *nodeRef, java::ArrayList<java::String> *lossesRef);

private:
    static const double PICK_RADIUS_FRACTION;

    /** Pick radius for points with no size (see the class). */
    static double pickRadius(const java::ArrayList<Vector3Dd> &points);

    _WrlGeometryNodeImporter() = delete;

    /// BORROW: `nodeRef`, `fieldRef`: valid during the call; never deleted here.
    /// ARENA (return): node of the document tables; deleted with its `WrlDocument`; may be null.
    static const WrlNode *nodeOf(const WrlNode *nodeRef, const char *fieldRef);

    /**
    Index of the attribute of a corner: from `indexes` when it is not empty,
    else the point (per vertex) or the face (per face) of the corner.
    @return -1 when it is out of [0, `count`)
    */
    /// BORROW: `outOfRangeRef`: valid during the call; never deleted here.
    static int attributeIndex(bool perVertex, const java::ArrayList<int> &indexes, int corner, int point,
        int face, int count, bool *outOfRangeRef);
};

#endif
