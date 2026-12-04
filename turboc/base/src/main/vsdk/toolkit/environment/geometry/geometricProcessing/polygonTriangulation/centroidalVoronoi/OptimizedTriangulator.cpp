#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydMethod.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

// One point inside each region enclosed by the boundary.
static ArrayList<Vector2Dd> findInteriorSeeds(const _ConstrainedMesh& mesh)
{
    ArrayList<Vector2Dd> seeds;
    _HandleMap<_DelaunayMeshFaceBase2*, BOOLEAN> visited(FALSE);
    const _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    const _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        _DelaunayMeshFaceBase2* const start = *it;
        if (!start->isInDomain() || visited.get(start)) {
            continue;
        }
        visited.get(start) = TRUE;
        _DelaunayMeshFaceBase2* largest = start;
        ArrayList<_DelaunayMeshFaceBase2*> pending;
        pending.add(start);
        while (!pending.isEmpty()) {
            _DelaunayMeshFaceBase2* const face = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            if (signedArea(mesh, face) > signedArea(mesh, largest)) {
                largest = face;
            }
            for (int i = 0; i < 3; ++i) {
                _DelaunayMeshFaceBase2* const neighbor = face->neighbor(i);
                if (!face->isConstrained(i) && !visited.get(neighbor)) {
                    visited.get(neighbor) = TRUE;
                    pending.add(neighbor);
                }
            }
        }
        seeds.add(_PlanarConstructions::centroid(largest->vertex(0)->point(),
            largest->vertex(1)->point(), largest->vertex(2)->point()));
    }
    return seeds;
}

OptimizedTriangulator::OptimizedTriangulator(double desiredEdgeLength, int triangleCount, int iterations)
    : RefinedTriangulator(desiredEdgeLength, triangleCount)
    , lloydIterations(iterations)
{
}

void OptimizedTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh) const
{
    RefinedTriangulator::buildMesh(boundary, mesh);
    if (lloydIterations > 0) {
        optimizeWithLloydMethod(mesh, lloydIterations, findInteriorSeeds(mesh));
        markDomainInTriangulation(mesh);
    }
}
