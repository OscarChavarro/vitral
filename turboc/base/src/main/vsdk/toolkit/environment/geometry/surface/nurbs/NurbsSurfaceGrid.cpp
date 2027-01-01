#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/SurfaceGridSampler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

const double NurbsSurfaceGrid::ANGULAR_DEFLECTION = 0.17453292519943295;
const double NurbsSurfaceGrid::RELATIVE_DEFLECTION = 0.002;

/// Distance between points on the same place, as a fraction of the diagonal of the box
static const double RELATIVE_COINCIDENCE = 1.0e-9;

/**
@return knots where the first derivative may not be continuous
*/
static ArrayList<double>
findCorners(const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree)
{
    ArrayList<double> result;
    for (int i = knots.getLower(); i <= knots.getUpper(); i++) {
        if (multiplicities(i) >= degree) {
            result.add(knots(i));
        }
    }
    return result;
}

NurbsSurfaceGrid::NurbsSurfaceGrid(
    const NurbsSurface& surface, double angularDeflection, double relativeDeflection)
    : coincidenceDistance(0.0)
{
    if (!(angularDeflection > 0.0) || !(relativeDeflection > 0.0)) {
        throw IllegalArgumentException("NurbsSurfaceGrid: the deflections must be positive");
    }
    /// OWN: deleted here.
    double* minMax = surface.getMinMax();
    const double size =
        Vector3Dd(minMax[3] - minMax[0], minMax[4] - minMax[1], minMax[5] - minMax[2]).length();
    delete[] minMax;
    coincidenceDistance = RELATIVE_COINCIDENCE * size;

    double uFirst;
    double uLast;
    double vFirst;
    double vLast;
    surface.computeBounds(uFirst, uLast, vFirst, vLast);
    SurfaceGridSampler sampler(surface, angularDeflection, relativeDeflection * size);
    sampler.setRange(uFirst, uLast, vFirst, vLast);
    const ArrayList<double> uCorners =
        findCorners(surface.getUKnots(), surface.getUMultiplicities(), surface.getUDegree());
    const ArrayList<double> vCorners =
        findCorners(surface.getVKnots(), surface.getVMultiplicities(), surface.getVDegree());
    sampler.divide(uCorners, vCorners);
    sampler.refineCells();

    uParameters = sampler.getULines();
    vParameters = sampler.getVLines();
    for (long i = 0; i < uParameters.size(); i++) {
        for (long j = 0; j < vParameters.size(); j++) {
            points.add(surface.evaluatePoint(uParameters.get(i), vParameters.get(j)));
            normals.add(sampler.evaluateNormal(uParameters.get(i), vParameters.get(j)));
        }
    }
}

/**
@return true if all the points of a line of the grid are on the same place
*/
BOOLEAN
NurbsSurfaceGrid::isLineCollapsed(BOOLEAN constantU, int lineIndex) const
{
    const int count = constantU ? getVCount() : getUCount();
    const Vector3Dd& first = getPoint(constantU ? lineIndex : 0, constantU ? 0 : lineIndex);
    for (int k = 1; k < count; k++) {
        const Vector3Dd& point = getPoint(constantU ? lineIndex : k, constantU ? k : lineIndex);
        if (point.distance(first) > coincidenceDistance) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
@return true if the first line and the last one are on the same place
*/
BOOLEAN
NurbsSurfaceGrid::areBordersJoined(BOOLEAN constantU) const
{
    const int count = constantU ? getVCount() : getUCount();
    for (int k = 0; k < count; k++) {
        const Vector3Dd& first = getPoint(constantU ? 0 : k, constantU ? k : 0);
        const Vector3Dd& last = getPoint(constantU ? getUCount() - 1 : k, constantU ? k : getVCount() - 1);
        if (first.distance(last) > coincidenceDistance) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
@param outVertices receives the vertex of each point of the grid
@param outPositions receives the positions of the vertices
*/
void
NurbsSurfaceGrid::assignVertices(ArrayList<int>& outVertices, ArrayList<Vector3Dd>& outPositions) const
{
    const int uLast = getUCount() - 1;
    const int vLast = getVCount() - 1;
    const BOOLEAN uJoined = areBordersJoined(TRUE);
    const BOOLEAN vJoined = areBordersJoined(FALSE);
    const BOOLEAN uCollapsed[2] = {isLineCollapsed(TRUE, 0), isLineCollapsed(TRUE, uLast)};
    const BOOLEAN vCollapsed[2] = {isLineCollapsed(FALSE, 0), isLineCollapsed(FALSE, vLast)};
    for (int i = 0; i <= uLast; i++) {
        for (int j = 0; j <= vLast; j++) {
            // The point of the grid, not after this one, that has the same vertex
            int uSame = uJoined && i == uLast ? 0 : i;
            int vSame = vJoined && j == vLast ? 0 : j;
            if ((uSame == 0 && uCollapsed[0]) || (uSame == uLast && uCollapsed[1])) {
                vSame = 0;
            }
            if ((vSame == 0 && vCollapsed[0]) || (vSame == vLast && vCollapsed[1])) {
                uSame = 0;
            }
            if (uSame != i || vSame != j) {
                outVertices.add(outVertices.get(indexOf(uSame, vSame)));
                continue;
            }
            outVertices.add((int)outPositions.size());
            outPositions.add(getPoint(i, j));
        }
    }
}

/**
Adds a triangle, unless two of its vertices are the same one.
*/
void
NurbsSurfaceGrid::addTriangle(ArrayList<ArrayList<int> >& faces, int first, int second, int third)
{
    if (first == second || second == third || third == first) {
        return;
    }
    ArrayList<int> face;
    face.add(first);
    face.add(second);
    face.add(third);
    faces.add(face);
}

/**
@return true if a side of a triangle has no triangle at the other side
*/
BOOLEAN
NurbsSurfaceGrid::hasBorder(const ArrayList<ArrayList<int> >& faces, long vertexCount)
{
    // C++ port note: the cpp port uses a map whose key is the product of two vertices, in 64 bits. Here
    // each vertex has the list of the sides that leave from it, as `long` has 32 bits. The side `k` of
    // the face `f` is the number `3 * f + k`, and -1 ends a list.
    ArrayList<long> firstSides;
    ArrayList<long> nextSides;
    long i;
    for (i = 0; i < vertexCount; i++) {
        firstSides.add(-1L);
    }
    for (i = 0; i < 3 * faces.size(); i++) {
        const int start = faces.get(i / 3).get(i % 3);
        nextSides.add(firstSides.get(start));
        firstSides.set(start, i);
    }
    for (i = 0; i < 3 * faces.size(); i++) {
        const int start = faces.get(i / 3).get(i % 3);
        const int end = faces.get(i / 3).get((i + 1) % 3);
        long side = firstSides.get(end);
        while (side >= 0 && faces.get(side / 3).get((side + 1) % 3) != start) {
            side = nextSides.get(side);
        }
        if (side < 0) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
@return volume inside of closed faces, negative if their exterior is inside
*/
double
NurbsSurfaceGrid::calculateVolume(
    const ArrayList<Vector3Dd>& positions, const ArrayList<ArrayList<int> >& faces)
{
    const Vector3Dd& origin = positions.get(0);
    double volume = 0.0;
    for (long f = 0; f < faces.size(); f++) {
        const Vector3Dd first = positions.get(faces.get(f).get(0)).subtract(origin);
        const Vector3Dd second = positions.get(faces.get(f).get(1)).subtract(origin);
        const Vector3Dd third = positions.get(faces.get(f).get(2)).subtract(origin);
        volume += first.dotProduct(second.crossProduct(third)) / 6.0;
    }
    return volume;
}

/// OWN (return): new solid, null when it can not be built; the caller deletes it.
PolyhedralBoundedSolid*
NurbsSurfaceGrid::createPolyhedralBoundedSolid() const
{
    ArrayList<int> vertices;
    ArrayList<Vector3Dd> positions;
    assignVertices(vertices, positions);

    ArrayList<ArrayList<int> > faces;
    for (int i = 0; i + 1 < getUCount(); i++) {
        for (int j = 0; j + 1 < getVCount(); j++) {
            const int origin = vertices.get(indexOf(i, j));
            const int opposite = vertices.get(indexOf(i + 1, j + 1));
            addTriangle(faces, origin, vertices.get(indexOf(i + 1, j)), opposite);
            addTriangle(faces, origin, opposite, vertices.get(indexOf(i, j + 1)));
        }
    }
    if (faces.size() == 0) {
        return NULL;
    }
    if (!hasBorder(faces, positions.size()) && calculateVolume(positions, faces) < 0.0) {
        for (long f = 0; f < faces.size(); f++) {
            const int second = faces.get(f).get(1);
            faces.get(f).set(1, faces.get(f).get(2));
            faces.get(f).set(2, second);
        }
    }
    const PolygonMesh mesh(positions, faces);
    return mesh.exportToPolyhedralBoundedSolid();
}
