#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/encroachedSegments/_TriangulationConformer2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/constrainedDelaunay/_MarkDomainInTriangulation.h"

void GabrielTriangulator::buildMesh(const ArrayList<_BoundaryEdge>& boundary, _ConstrainedMesh& mesh) const
{
    insertBoundary(boundary, 0.0, mesh);
    _DiametralCircleCriterion criterion;
    _TriangulationConformer2 conformer(mesh, criterion);
    conformer.makeConforming();
    markDomainInTriangulation(mesh);
}
