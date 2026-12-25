#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
BOOLEAN GeometryTriangulator::exportToTriangleMeshGroup(Geometry* geometryRef, TriangleMeshGroup& outGroup)
{
    if ( geometryRef == 0 ) {
        return FALSE;
    }

    if ( geometryRef->instanceOf(TriangleMeshGroup::CLASS) ) {
        /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
        TriangleMeshGroup* groupRef = (TriangleMeshGroup*)geometryRef;
        // Its materials and textures stay owned by `groupRef`
        outGroup.setMeshes(groupRef->getMeshes());
        return TRUE;
    }

    if ( geometryRef->instanceOf(TriangleMesh::CLASS) ) {
        /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
        TriangleMesh* meshRef = (TriangleMesh*)geometryRef;
        outGroup.getMeshes().clear();
        outGroup.addMesh(*meshRef);
        return TRUE;
    }

    if ( geometryRef->instanceOf(QuadMesh::CLASS) ) {
        /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
        QuadMesh* quadMeshRef = (QuadMesh*)geometryRef;
        /// OWN: deleted in this function.
        TriangleMeshGroup* tmp = quadMeshRef->exportToTriangleMeshGroup();
        if ( tmp == 0 ) return FALSE;
        outGroup.setMeshes(tmp->getMeshes());
        delete tmp;
        return TRUE;
    }

    if ( geometryRef->instanceOf(TriangleStripMesh::CLASS) ) {
        /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
        TriangleStripMesh* stripsRef = (TriangleStripMesh*)geometryRef;
        /// OWN: deleted in this function.
        TriangleMesh* mesh = stripsRef->exportToTriangleMesh();
        if ( mesh == 0 ) return FALSE;
        outGroup.getMeshes().clear();
        outGroup.addMesh(*mesh);
        delete mesh;
        return TRUE;
    }

    if ( geometryRef->instanceOf(FunctionalExplicitSurface::CLASS) ) {
        /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
        FunctionalExplicitSurface* surfaceRef = (FunctionalExplicitSurface*)geometryRef;
        /// BORROW: result of `FunctionalExplicitSurface::getInternalTriangleMesh`; valid in this
        /// function; never deleted here.
        TriangleMesh* meshRef = surfaceRef->getInternalTriangleMesh();
        if ( meshRef == 0 ) return FALSE;
        outGroup.getMeshes().clear();
        outGroup.addMesh(*meshRef);
        return TRUE;
    }

    return FALSE;
}
