#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurfaceGrid.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/SurfaceGridSampler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

constexpr double NurbsSurfaceGrid::ANGULAR_DEFLECTION;
constexpr double NurbsSurfaceGrid::RELATIVE_DEFLECTION;

/// Distance between points on the same place, as a fraction of the diagonal of the box
static const double RELATIVE_COINCIDENCE = 1.0e-9;

/**
@return knots where the first derivative may not be continuous
*/
static java::ArrayList<double>
findCorners(const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree)
{
    java::ArrayList<double> result;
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
        throw java::IllegalArgumentException("NurbsSurfaceGrid: the deflections must be positive");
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
    sampler.divide(findCorners(surface.getUKnots(), surface.getUMultiplicities(), surface.getUDegree()),
        findCorners(surface.getVKnots(), surface.getVMultiplicities(), surface.getVDegree()));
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
bool
NurbsSurfaceGrid::isLineCollapsed(bool constantU, int lineIndex) const
{
    const int count = constantU ? getVCount() : getUCount();
    const Vector3Dd& first = constantU ? getPoint(lineIndex, 0) : getPoint(0, lineIndex);
    for (int k = 1; k < count; k++) {
        const Vector3Dd& point = constantU ? getPoint(lineIndex, k) : getPoint(k, lineIndex);
        if (point.distance(first) > coincidenceDistance) {
            return false;
        }
    }
    return true;
}

/**
@return true if the first line and the last one are on the same place
*/
bool
NurbsSurfaceGrid::areBordersJoined(bool constantU) const
{
    const int count = constantU ? getVCount() : getUCount();
    for (int k = 0; k < count; k++) {
        const Vector3Dd& first = constantU ? getPoint(0, k) : getPoint(k, 0);
        const Vector3Dd& last = constantU ? getPoint(getUCount() - 1, k) : getPoint(k, getVCount() - 1);
        if (first.distance(last) > coincidenceDistance) {
            return false;
        }
    }
    return true;
}

/**
@param outVertices receives the vertex of each point of the grid
@param outPositions receives the positions of the vertices
*/
void
NurbsSurfaceGrid::assignVertices(java::ArrayList<int>& outVertices, java::ArrayList<Vector3Dd>& outPositions) const
{
    const int uLast = getUCount() - 1;
    const int vLast = getVCount() - 1;
    const bool uJoined = areBordersJoined(true);
    const bool vJoined = areBordersJoined(false);
    const bool uCollapsed[2] = {isLineCollapsed(true, 0), isLineCollapsed(true, uLast)};
    const bool vCollapsed[2] = {isLineCollapsed(false, 0), isLineCollapsed(false, vLast)};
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
NurbsSurfaceGrid::addTriangle(java::ArrayList<java::ArrayList<int> >& faces, int first, int second, int third)
{
    if (first == second || second == third || third == first) {
        return;
    }
    java::ArrayList<int> face;
    face.add(first);
    face.add(second);
    face.add(third);
    faces.add(face);
}

/**
@return true if a side of a triangle has no triangle at the other side
*/
bool
NurbsSurfaceGrid::hasBorder(const java::ArrayList<java::ArrayList<int> >& faces, long vertexCount)
{
    // The product of two vertices does not fit in 32 bits, the size of `long` in some systems
    const long long count = vertexCount;
    java::HashMap<long long, bool> sides;
    for (long f = 0; f < faces.size(); f++) {
        for (int k = 0; k < 3; k++) {
            sides.put(faces.get(f).get(k) * count + faces.get(f).get((k + 1) % 3), true);
        }
    }
    for (long f = 0; f < faces.size(); f++) {
        for (int k = 0; k < 3; k++) {
            if (!sides.containsKey(faces.get(f).get((k + 1) % 3) * count + faces.get(f).get(k))) {
                return true;
            }
        }
    }
    return false;
}

/**
@return volume inside of closed faces, negative if their exterior is inside
*/
double
NurbsSurfaceGrid::calculateVolume(
    const java::ArrayList<Vector3Dd>& positions, const java::ArrayList<java::ArrayList<int> >& faces)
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
    java::ArrayList<int> vertices;
    java::ArrayList<Vector3Dd> positions;
    assignVertices(vertices, positions);

    java::ArrayList<java::ArrayList<int> > faces;
    for (int i = 0; i + 1 < getUCount(); i++) {
        for (int j = 0; j + 1 < getVCount(); j++) {
            const int origin = vertices.get(indexOf(i, j));
            const int opposite = vertices.get(indexOf(i + 1, j + 1));
            addTriangle(faces, origin, vertices.get(indexOf(i + 1, j)), opposite);
            addTriangle(faces, origin, opposite, vertices.get(indexOf(i, j + 1)));
        }
    }
    if (faces.size() == 0) {
        return nullptr;
    }
    if (!hasBorder(faces, positions.size()) && calculateVolume(positions, faces) < 0.0) {
        for (long f = 0; f < faces.size(); f++) {
            const int second = faces.get(f).get(1);
            faces.get(f).set(1, faces.get(f).get(2));
            faces.get(f).set(2, second);
        }
    }
    return PolygonMesh(positions, faces).exportToPolyhedralBoundedSolid();
}
