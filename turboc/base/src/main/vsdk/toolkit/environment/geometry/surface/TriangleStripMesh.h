#ifndef __TRIANGLE_STRIP_MESH__
#define __TRIANGLE_STRIP_MESH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
class Ray;
class RayHit;
class TriangleMesh;

class TriangleStripMesh : public Surface {
private:
    // Basic mesh data model
    String name;
    ArrayList<Vertex> vertexes;
    ArrayList< ArrayList<int> > strips;

    /// OWN (return): new object; the caller deletes it.
    double* calculateMinMaxPositions() const;

    /**
    The triangle that a ray hits nearest to a distance.
    @param nearT the distance: 0 to look for the first hit
    @param outT receives the distance of the hit
    @param outNormal receives the unit normal of the triangle, on the side
    of the triangles of exportToTriangleMesh
    @return TRUE if the ray hits any triangle
    */
    BOOLEAN findTriangle(const Ray& ray, double nearT, double& outT, Vector3Dd& outNormal) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    TriangleStripMesh();

    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;

    const ArrayList<Vertex>& getVertexes() const;
    Vertex getVertexAt(int index) const;
    void setVertexes(const ArrayList<Vertex>& vertexes);

    void setStrips(const ArrayList< ArrayList<int> >& indexes);
    ArrayList< ArrayList<int> >& getStrips();

    /**
    The triangles of the strips, as a triangle mesh sharing the vertex
    positions: in each strip, every vertex after the first two closes a
    triangle with the two before it, alternating their order so all the
    triangles keep the orientation of the first one. Triangles with a
    repeated vertex (used to join strips) are skipped.
    @return a new mesh with positions and triangles only, owned by the
    caller, or null if there are no vertexes or strips
    */
    /// OWN (return): new object; the caller deletes it.
    TriangleMesh* exportToTriangleMesh() const;

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;
};

#endif
