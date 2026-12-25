#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/FunctionalExplicitSurfaceVoxelization.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshVoxelization.h"
void FunctionalExplicitSurfaceVoxelization::doVoxelization(
    FunctionalExplicitSurface& surface,
    VoxelVolume& vv,
    const Matrix4x4d& M,
    ProgressMonitor* reporterRef)
{
    /// BORROW: result of `FunctionalExplicitSurface::getInternalTriangleMesh`; valid in this
    /// function; never deleted here.
    TriangleMesh* meshRef = surface.getInternalTriangleMesh();
    if ( meshRef == 0 ) return;
    TriangleMeshVoxelization::doVoxelization(*meshRef, vv, M, reporterRef);
}
