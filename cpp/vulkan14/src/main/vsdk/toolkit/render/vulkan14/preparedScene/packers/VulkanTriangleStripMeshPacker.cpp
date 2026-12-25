#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleStripMeshPacker.h"

bool
VulkanTriangleStripMeshPacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const TriangleStripMesh *mesh = dynamic_cast<const TriangleStripMesh *>(&geometry);
    if (mesh == nullptr) {
        return false;
    }
    // The getter of the strips is not const, and is only read here
    const java::ArrayList<java::ArrayList<int> > &strips =
        const_cast<TriangleStripMesh *>(mesh)->getStrips();
    const java::ArrayList<Vertex> &vertices = mesh->getVertexes();
    java::ArrayList<double> positions;
    java::ArrayList<double> normals;
    java::ArrayList<double> textureCoordinates;
    for (long int s = 0; s < strips.size(); s++) {
        const java::ArrayList<int> &strip = strips.get(s);
        for (long int i = 2; i < strip.size(); i++) {
            // The order of `TriangleStripMesh::findTriangle`, that
            // gives the side of the normal
            const bool isEven = i % 2 == 0;
            const int triangle[3] = {strip.get(isEven ? i - 2 : i - 1),
                strip.get(isEven ? i - 1 : i - 2), strip.get(i)};
            Vector3Dd p[3];
            bool isValid = true;
            for (int k = 0; k < 3; k++) {
                isValid = isValid && triangle[k] >= 0 && triangle[k] < vertices.size();
                if (isValid) {
                    p[k] = vertices.get(triangle[k]).getPosition();
                }
            }
            const Vector3Dd normal = p[1].subtract(p[0]).crossProduct(p[2].subtract(p[0]));
            const double length = normal.length();
            if (!isValid || !(length > 0.0)) {
                continue;
            }
            for (int k = 0; k < 3; k++) {
                positions.add(p[k].x());
                positions.add(p[k].y());
                positions.add(p[k].z());
                normals.add(normal.x() / length);
                normals.add(normal.y() / length);
                normals.add(normal.z() / length);
                textureCoordinates.add(0.0);
                textureCoordinates.add(0.0);
            }
        }
    }
    VulkanTriangleMeshPacker::packTriangles(
        positions, normals, textureCoordinates, tables, false);
    return true;
}
