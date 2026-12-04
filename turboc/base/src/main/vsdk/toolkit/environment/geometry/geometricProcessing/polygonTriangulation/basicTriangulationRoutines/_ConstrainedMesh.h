#ifndef CONSTRAINED_MESH_H
#define CONSTRAINED_MESH_H

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_ConstrainedDelaunayTriangulation2.h"

// Triangulation shared by all the algorithms, and the operations on it that do
// not belong to any of them.

class _ConstrainedMesh : public _ConstrainedDelaunayTriangulation2 {
public:
    _ConstrainedMesh() {}
    virtual ~_ConstrainedMesh() {}
};

class _BoundaryEdge {
public:
    Vector2Dd start;
    Vector2Dd end;

    _BoundaryEdge() {}
    _BoundaryEdge(const Vector2Dd& startPoint, const Vector2Dd& endPoint)
        : start(startPoint), end(endPoint) {}

    BOOLEAN operator==(const _BoundaryEdge& other) const
    {
        return start == other.start && end == other.end;
    }
};

// Splits long boundary edges into equal pieces close to the desired length.
// Edges are not split when the length is zero.
void insertBoundary(const ArrayList<_BoundaryEdge>& boundary, double edgeLength, _ConstrainedMesh& mesh);

double signedArea(const _ConstrainedMesh& mesh, _ConstrainedMesh::FaceHandle face);
double interiorArea(const _ConstrainedMesh& mesh);

#endif
