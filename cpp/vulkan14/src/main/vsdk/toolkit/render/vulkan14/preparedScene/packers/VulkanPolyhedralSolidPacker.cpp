#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonTable.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolyhedralSolidPacker.h"

/** @return false when a contour of the face has no edges: no ray hits it */
static bool
isClosed(_PolyhedralBoundedSolidFace &face)
{
    CircularArrayList<_PolyhedralBoundedSolidLoop *> &loops = face.getBoundariesList();
    for (long int i = 0; i < loops.size(); i++) {
        if (loops.get(i)->getBoundaryStartHalfEdge() == nullptr) {
            return false;
        }
    }
    return loops.size() > 0;
}

VulkanPolyhedralSolidPacker::VulkanPolyhedralSolidPacker(bool hasTolerance)
    : hasTolerance(hasTolerance)
{
}

bool
VulkanPolyhedralSolidPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    // The getters of the topology are not const, and are only read here
    PolyhedralBoundedSolid *solid = const_cast<PolyhedralBoundedSolid *>(
        dynamic_cast<const PolyhedralBoundedSolid *>(&geometry));
    if (solid == nullptr) {
        return false;
    }
    const double tolerance = hasTolerance ?
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid).bigEpsilon() : 0.0;
    VulkanPolygonTable table(false, false);
    CircularArrayList<_PolyhedralBoundedSolidFace *> &faces = solid->getPolygonsList();
    for (long int f = 0; f < faces.size(); f++) {
        _PolyhedralBoundedSolidFace *face = faces.get(f);
        InfinitePlane *plane = face != nullptr ? face->getContainingPlane() : nullptr;
        if (plane == nullptr) {
            continue;
        }
        if (isClosed(*face)) {
            CircularArrayList<_PolyhedralBoundedSolidLoop *> &loops = face->getBoundariesList();
            table.beginFace(plane->getNormal(),
                plane->projectPoint(
                    loops.get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition()),
                tolerance);
            for (long int i = 0; i < loops.size(); i++) {
                table.beginLoop(VulkanPolygonTable::PARITY);
                _PolyhedralBoundedSolidHalfEdge *start = loops.get(i)->getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge *edge = start;
                do {
                    table.addVertex(edge->getStartingVertex()->getPosition());
                    edge = edge->next();
                } while (edge != start);
            }
        }
        delete plane;
    }
    table.write(tables);
    return true;
}
