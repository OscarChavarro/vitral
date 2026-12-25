#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygon2DPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolygonTable.h"

bool
VulkanPolygon2DPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const Polygon2D *polygon = dynamic_cast<const Polygon2D *>(&geometry);
    if (polygon == nullptr) {
        return false;
    }
    VulkanPolygonTable table(false, false);
    bool isStarted = false;
    for (long int i = 0; i < polygon->getLoops().size(); i++) {
        _Polygon2DContour *contour = polygon->getLoops().get(i);
        const java::ArrayList<Vertex2D> &vertices = contour->getVertices();
        if (vertices.size() < 3) {
            continue;
        }
        if (!isStarted) {
            table.beginFace(Vector3Dd(0.0, 0.0, 1.0),
                Vector3Dd(vertices.get(0).getX(), vertices.get(0).getY(), 0.0), 0.0);
            isStarted = true;
        }
        // The last contour that contains the point decides
        table.beginLoop(contour->getExteriorContour() == nullptr ? VulkanPolygonTable::FULL :
            VulkanPolygonTable::EMPTY);
        for (long int k = 0; k < vertices.size(); k++) {
            table.addVertex(Vector3Dd(vertices.get(k).getX(), vertices.get(k).getY(), 0.0));
        }
    }
    table.write(tables);
    return true;
}
