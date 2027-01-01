#ifndef __NURBS_SURFACE_GRID__
#define __NURBS_SURFACE_GRID__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class NurbsSurface;
class PolyhedralBoundedSolid;

/**
Points and normals of a complete NURBS surface on lines of constant u and v,
as close as its curvature needs (see `SurfaceGridSampler`). It is what the
surface is drawn with, and the vertices of its boundary representation.

It keeps nothing of the surface.
*/
class NurbsSurfaceGrid {
public:
    /// Largest angle that the normal turns between two lines, in radians: 10 degrees
    static const double ANGULAR_DEFLECTION;
    /// Largest distance to the surface, as a fraction of the diagonal of its box
    static const double RELATIVE_DEFLECTION;

    /**
    @throws IllegalArgumentException if a deflection is not positive
    */
    explicit NurbsSurfaceGrid(const NurbsSurface& surface, double angularDeflection = ANGULAR_DEFLECTION,
        double relativeDeflection = RELATIVE_DEFLECTION);

    /// Lines of constant u, at least 2
    int getUCount() const { return (int)uParameters.size(); }
    /// Lines of constant v, at least 2
    int getVCount() const { return (int)vParameters.size(); }
    double getUParameter(int uIndex) const { return uParameters.get(uIndex); }
    double getVParameter(int vIndex) const { return vParameters.get(vIndex); }
    const Vector3Dd& getPoint(int uIndex, int vIndex) const { return points.get(indexOf(uIndex, vIndex)); }
    /// Unit normal, in the direction of the derivative in u by the one in v
    const Vector3Dd& getNormal(int uIndex, int vIndex) const { return normals.get(indexOf(uIndex, vIndex)); }

    /**
    Builds the boundary representation of the surface, with two triangles per
    cell. Points of opposite borders on the same place are one vertex, and so
    are all the ones of a border that is a point (the pole of a sphere):
      - A surface without border (a sphere, a torus) is a solid, with its
        faces counterclockwise from the exterior.
      - Any other one is a lamina: two sheets on the same place joined at the
        border, as in `PolygonMesh::exportToPolyhedralBoundedSolid`.
    @return a new solid, or null if the triangles do not make an oriented
    2-manifold (a surface that is a line, or folded on itself)
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* createPolyhedralBoundedSolid() const;

private:
    ArrayList<double> uParameters;
    ArrayList<double> vParameters;
    ArrayList<Vector3Dd> points;
    ArrayList<Vector3Dd> normals;
    /// Points closer than this are on the same place
    double coincidenceDistance;

    long indexOf(int uIndex, int vIndex) const { return (long)uIndex * vParameters.size() + vIndex; }
    BOOLEAN isLineCollapsed(BOOLEAN constantU, int lineIndex) const;
    BOOLEAN areBordersJoined(BOOLEAN constantU) const;
    void assignVertices(ArrayList<int>& outVertices, ArrayList<Vector3Dd>& outPositions) const;
    static void addTriangle(ArrayList<ArrayList<int> >& faces, int first, int second, int third);
    static BOOLEAN hasBorder(const ArrayList<ArrayList<int> >& faces, long vertexCount);
    static double calculateVolume(
        const ArrayList<Vector3Dd>& positions, const ArrayList<ArrayList<int> >& faces);
};

#endif
