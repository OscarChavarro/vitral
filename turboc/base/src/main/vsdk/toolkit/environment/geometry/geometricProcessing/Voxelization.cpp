#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/FunctionalExplicitSurfaceVoxelization.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshGroupVoxelization.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshVoxelization.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.h"
void Voxelization::doVoxelization(
    Geometry& geometry,
    VoxelVolume& vv,
    const Matrix4x4d& M,
    ProgressMonitor* reporterRef)
{
    if ( geometry.instanceOf(TriangleMesh::CLASS) ) {
        /// BORROW: `geometry`; valid in this function; never deleted here.
        TriangleMesh* meshRef = (TriangleMesh*)&geometry;
        TriangleMeshVoxelization::doVoxelization(*meshRef, vv, M, reporterRef);
        return;
    }
    if ( geometry.instanceOf(TriangleMeshGroup::CLASS) ) {
        /// BORROW: `geometry`; valid in this function; never deleted here.
        TriangleMeshGroup* meshGroupRef = (TriangleMeshGroup*)&geometry;
        TriangleMeshGroupVoxelization::doVoxelization(*meshGroupRef, vv, M, reporterRef);
        return;
    }
    if ( geometry.instanceOf(FunctionalExplicitSurface::CLASS) ) {
        /// BORROW: `geometry`; valid in this function; never deleted here.
        FunctionalExplicitSurface* surfaceRef = (FunctionalExplicitSurface*)&geometry;
        FunctionalExplicitSurfaceVoxelization::doVoxelization(*surfaceRef, vv, M, reporterRef);
        return;
    }

    int nx = vv.getXSize();
    int ny = vv.getYSize();
    int nz = vv.getZSize();
    int nmax;
    /// OWN: deleted in this function.
    double* minmax = geometry.getMinMax();
    double greaterScale, sx, sy, sz;

    sx = minmax[3]-minmax[0];
    sy = minmax[4]-minmax[1];
    sz = minmax[5]-minmax[2];
    greaterScale = sx;
    if ( sy > greaterScale ) {
        greaterScale = sy;
    }
    if ( sz > greaterScale ) {
        greaterScale = sz;
    }

    delete [] minmax;

    nmax = nx;
    if ( ny > nmax ) nmax = ny;
    if ( nz > nmax ) nmax = nz;
    int containmentStatus;
    int x, y, z;
    Vector3Dd p;
    Vector3Dd transformedP;

    if ( reporterRef != 0 ) {
        reporterRef->begin();
    }
    for ( x = 0; x < nx; x++ ) {
        for ( y = 0; y < ny; y++ ) {
            if ( reporterRef != 0 ) {
                reporterRef->update(0, nx*ny, x*ny);
            }
            for ( z = 0; z < nz; z++ ) {
                p = vv.getVoxelPosition(x, y, z);
                transformedP = M.multiply(p);
                containmentStatus = geometry.doContainmentTest(
                        transformedP, (1/((double)nmax) * greaterScale));
                if ( containmentStatus == Geometry::INSIDE ||
                     containmentStatus == Geometry::LIMIT ) {
                    vv.putVoxel(x, y, z, (char)-1);
                }
            }
        }
    }
    if ( reporterRef != 0 ) {
        reporterRef->end();
    }
}
