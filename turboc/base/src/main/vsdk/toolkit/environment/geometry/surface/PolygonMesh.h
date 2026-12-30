//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

#ifndef __POLYGON_MESH__
#define __POLYGON_MESH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
A mesh of planar polygons with any number of sides, convex or not, as the
VRML 97 `IndexedFaceSet` gives them when its faces are not all triangles or
all quadrilaterals. The polygons are kept as they are: they are never split
into triangles.

Each face is a list of vertex indexes, counterclockwise seen from its front.
Optionally each vertex has a normal, a color and texture coordinates (an
empty list means none). The mesh also keeps three hints of its source:
  - `convex`: every face is convex (queries do not depend on it);
  - `solid`: only the front of the faces is meant to be seen (rays hit both
    sides anyway);
  - `creaseAngle`, in radians: where shading normals are smoothed when there
    are no vertex normals. Not applied yet: without vertex normals the faces
    are shaded flat.

A mesh is valid when every face has at least 3 vertices, every index refers
to a vertex, and every attribute list is empty or has one element per
vertex. An invalid mesh is not hit by rays and has indeterminate bounds.

It is a surface: it bounds no volume by itself, and takes part in CSG only
through its boundary representation (see `exportToPolyhedralBoundedSolid`).
The mesh is immutable.
*/
class PolygonMesh : public Surface {
private:
    ArrayList<Vector3Dd> positions;
    ArrayList<ArrayList<int> > faces;
    ArrayList<Vector3Dd> normals;
    ArrayList<ColorRgb> colors;
    ArrayList<Vector2Dd> uvs;
    BOOLEAN convex;
    BOOLEAN solid;
    double creaseAngle;

    BOOLEAN valid;
    /// Unit normal of each face (Newell's), zero for a degenerate face
    ArrayList<Vector3Dd> faceNormals;
    Vector3Dd minimum;
    Vector3Dd maximum;

    void computeDerivedData();

    /**
    Parameter of the hit of the ray with face `face`, edges and vertices
    included, if it is in [minT, maxT].
    */
    BOOLEAN faceHit(int face, const Ray& ray, double minT, double maxT,
        double& t) const;

    /**
    @return true when `p`, on the plane of face `face`, is inside the face
    or on its border (crossing number test in the projection on the
    coordinate plane most parallel to the face)
    */
    BOOLEAN containsPoint(int face, const Vector3Dd& p) const;

    /**
    Mean value coordinates of `p` on face `face` ([HORM2006]): one weight
    per vertex of the face, summing 1, also for concave faces.
    */
    void meanValueWeights(int face, const Vector3Dd& p,
        ArrayList<double>& weights) const;

    /**
    Point, normal (interpolated from the vertex normals when there are any)
    and texture coordinates of the hit at `t` on face `face`.
    */
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void fillDetail(const Ray& ray, double t, int face, BOOLEAN normalReversed,
        RayHit* hitRef) const;

    /**
    @return the status of a query that cannot be answered, or `Hit` when it
    can
    */
    RayFirstHitStatus::Value validateQuery(const Ray& ray,
        const RayCrossingQuery& query) const;

    /**
    The mesh as a closed polygon mesh: itself when every edge has a face on
    each side, else two sheets of opposite orientation joined at its border
    (see `exportToPolyhedralBoundedSolid`).
    @return false when the mesh is not an oriented 2-manifold
    */
    BOOLEAN closedPolygonMesh(ArrayList<Vector3Dd>& outPositions,
        ArrayList<ArrayList<int> >& outFaces) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    A mesh without vertex attributes, convex and solid false, crease angle 0
    (the defaults of VRML 97 are convex and solid true).
    */
    PolygonMesh(const ArrayList<Vector3Dd>& positions,
        const ArrayList<ArrayList<int> >& faces);
    PolygonMesh(const ArrayList<Vector3Dd>& positions,
        const ArrayList<ArrayList<int> >& faces,
        const ArrayList<Vector3Dd>& normals,
        const ArrayList<ColorRgb>& colors,
        const ArrayList<Vector2Dd>& uvs,
        BOOLEAN convex, BOOLEAN solid, double creaseAngle);
    virtual ~PolygonMesh() {}

    int getVertexCount() const;
    int getFaceCount() const;
    Vector3Dd getPosition(int vertex) const;
    const ArrayList<int>& getFace(int face) const;
    BOOLEAN hasNormals() const;
    BOOLEAN hasColors() const;
    BOOLEAN hasUvs() const;
    Vector3Dd getNormal(int vertex) const;
    ColorRgb getColor(int vertex) const;
    Vector2Dd getUv(int vertex) const;
    BOOLEAN isConvex() const;
    BOOLEAN isSolid() const;
    double getCreaseAngle() const;
    BOOLEAN isValid() const;

    /// OWN (return): new object; the caller deletes it.
    Geometry* copyGeometry() const;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outHitRef) const;

    /**
    The face that a ray crosses at a distance known up to its rounding.
    @param nearT the distance
    @param t receives the exact distance of the face
    @return index of the face, or -1 when there is none there
    */
    int getFaceNear(const Ray& ray, double nearT, double& t) const;

    /**
    Every hit with a face, in order of the parameter, `Unclassified` (the
    mesh has no interior), with the index of the face as surface index.
    */
    RayCrossingSupport::Value emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;
    /// BORROW: `resultRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus::Value queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* resultRef,
        RayBoundary* boundaryRef = NULL) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hitRef) const;

    /** Bounds of the vertices used by the faces. */
    void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const;

    /**
    Boundary representation of the mesh, built by
    `PolyhedralBoundedSolidMeshConstructions` with the same polygons:
      - When every edge has a face on each side (a closed mesh) it is the
        solid it bounds, one shell per connected part.
      - Otherwise it is a lamina ([MANT1988] 12.2): the faces as they are
        (the front sheet) plus their copies reversed (the back sheet), on
        the same places. Both sheets share the vertices on the border of the
        mesh, where they are joined, and the back sheet has its own copy of
        the other vertices. An edge between two border vertices that is not
        on the border (a chord) cannot be in both sheets: on the back sheet
        it is split at its middle by a new vertex.
    The faces must be planar.
    @return a new solid, owned by the caller, or nullptr when the mesh is
    not valid, has no faces or is not an oriented 2-manifold (with or
    without border)
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
