#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_LloydMethod.h"

// One point inside each region enclosed by the boundary.
static ArrayList<Vector2Dd> findInteriorSeeds(const _ConstrainedMesh& mesh)
{
    ArrayList<Vector2Dd> seeds;
    _HandleMap<_DelaunayMeshFaceBase2*, BOOLEAN> visited(FALSE);
    const _Triangulation2::FiniteFaceHandles faces = mesh.finiteFaceHandles();
    const _Triangulation2::FiniteFaceHandleIterator end = faces.end();
    for (_Triangulation2::FiniteFaceHandleIterator it = faces.begin(); it != end; ++it) {
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        _DelaunayMeshFaceBase2* const startRef = *it;
        if (!startRef->isInDomain() || visited.get(startRef)) {
            continue;
        }
        visited.get(startRef) = TRUE;
        /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is erased.
        _DelaunayMeshFaceBase2* largestRef = startRef;
        ArrayList<_DelaunayMeshFaceBase2*> pending;
        pending.add(startRef);
        while (!pending.isEmpty()) {
            /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
            /// erased.
            _DelaunayMeshFaceBase2* const faceRef = pending.get(pending.size() - 1);
            pending.remove(pending.size() - 1);
            if (signedArea(mesh, faceRef) > signedArea(mesh, largestRef)) {
                largestRef = faceRef;
            }
            for (int i = 0; i < 3; ++i) {
                /// ARENA: face of the `_CompactContainer` of the triangulation; valid until it is
                /// erased.
                _DelaunayMeshFaceBase2* const neighborRef = faceRef->neighbor(i);
                if (!faceRef->isConstrained(i) && !visited.get(neighborRef)) {
                    visited.get(neighborRef) = TRUE;
                    pending.add(neighborRef);
                }
            }
        }
        seeds.add(_PlanarConstructions::centroid(largestRef->vertex(0)->point(),
            largestRef->vertex(1)->point(), largestRef->vertex(2)->point()));
    }
    return seeds;
}

OptimizedTriangulator::OptimizedTriangulator(double desiredEdgeLength, int triangleCount, int iterations)
    : RefinedTriangulator(desiredEdgeLength, triangleCount)
    , lloydIterations(iterations)
{
}

void OptimizedTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary,
    const _InteriorConstraints& interior, _ConstrainedMesh& mesh) const
{
    RefinedTriangulator::buildMesh(boundary, interior, mesh);
    if (lloydIterations > 0) {
        optimizeWithLloydMethod(mesh, lloydIterations, findInteriorSeeds(mesh), interior.getPoints());
        markDomain(boundary, interior, mesh);
    }
}
