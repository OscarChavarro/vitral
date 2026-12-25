#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
bool GeometryTriangulator::exportToTriangleMeshGroup(Geometry* geometryRef, TriangleMeshGroup& outGroup)
{
    if ( geometryRef == 0 ) {
        return false;
    }

    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( TriangleMeshGroup* groupRef = dynamic_cast<TriangleMeshGroup*>(geometryRef) ) {
        // Its materials and textures stay owned by `groupRef`
        outGroup.setMeshes(groupRef->getMeshes());
        return true;
    }

    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( TriangleMesh* meshRef = dynamic_cast<TriangleMesh*>(geometryRef) ) {
        outGroup.getMeshes().clear();
        outGroup.addMesh(*meshRef);
        return true;
    }

    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( QuadMesh* quadMeshRef = dynamic_cast<QuadMesh*>(geometryRef) ) {
        /// OWN: deleted in this function.
        TriangleMeshGroup* tmp = quadMeshRef->exportToTriangleMeshGroup();
        if ( tmp == 0 ) return false;
        outGroup.setMeshes(tmp->getMeshes());
        delete tmp;
        return true;
    }

    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( TriangleStripMesh* stripsRef = dynamic_cast<TriangleStripMesh*>(geometryRef) ) {
        /// OWN: deleted in this function.
        TriangleMesh* mesh = stripsRef->exportToTriangleMesh();
        if ( mesh == 0 ) {
            return false;
        }
        outGroup.getMeshes().clear();
        outGroup.addMesh(*mesh);
        delete mesh;
        return true;
    }

    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    if ( FunctionalExplicitSurface* surfaceRef = dynamic_cast<FunctionalExplicitSurface*>(geometryRef) ) {
        /// BORROW: result of `FunctionalExplicitSurface::getInternalTriangleMesh`; valid in this
        /// function; never deleted here.
        TriangleMesh* meshRef = surfaceRef->getInternalTriangleMesh();
        if ( meshRef == 0 ) return false;
        outGroup.getMeshes().clear();
        outGroup.addMesh(*meshRef);
        return true;
    }

    return false;
}
