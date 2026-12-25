#ifndef __WRITER_COMMON__
#define __WRITER_COMMON__

#include <stddef.h>
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"

/**
C++ port helper shared by the scene writers: the triangle mesh to export
for a geometry, or null if it has none.
*/
/// BORROW: `gRef`: geometry of the caller; can be the result; never deleted here.
/// BORROW (return): the geometry itself or its internal mesh, or null; valid while the geometry
/// lives; never deleted by the caller.
inline TriangleMesh* writerMeshOf(Geometry* gRef)
{
    /// BORROW: parameter `gRef`; valid in this function; never deleted here.
    FunctionalExplicitSurface* surfaceRef =
        (gRef != NULL && gRef->instanceOf(FunctionalExplicitSurface::CLASS) ? (FunctionalExplicitSurface*)gRef : NULL);
    if ( surfaceRef != NULL ) {
        return surfaceRef->getInternalTriangleMesh();
    }
    return (gRef != NULL && gRef->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh*)gRef : NULL);
}

#endif
