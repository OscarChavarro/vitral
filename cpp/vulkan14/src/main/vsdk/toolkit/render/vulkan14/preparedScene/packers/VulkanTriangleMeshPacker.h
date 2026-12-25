#ifndef __VULKAN_TRIANGLE_MESH_PACKER__
#define __VULKAN_TRIANGLE_MESH_PACKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"

class TriangleMesh;

/** `TriangleMesh` and `TriangleMeshGroup` for `triangleMesh.glsl` */
class VulkanTriangleMeshPacker : public VulkanGeometryPacker {
  private:
    static void addTriangles(const TriangleMesh &mesh, java::ArrayList<double> &positions,
        java::ArrayList<double> &normals, java::ArrayList<double> &textureCoordinates);

  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
    /**
    Writes a list of triangles, for the packers of other surfaces that the
    CPU traces as triangles.
    @param positions nine values per triangle: its three vertices
    @param normals nine values per triangle: the normals of its vertices
    @param textureCoordinates six values per triangle: u and v of each vertex
    @param isTurnedToRay whether the normal of a hit is turned towards the
    ray, as `TriangleMesh` does, or given as it is
    @param type of the record: another one for a module that reads the table
    of triangles in its own way
    @return the index of the record
    */
    static int packTriangles(const java::ArrayList<double> &positions,
        const java::ArrayList<double> &normals,
        const java::ArrayList<double> &textureCoordinates, VulkanGeometryTables &tables,
        bool isTurnedToRay = true, int type = VulkanGeometryType::TRIANGLE_MESH);
};

#endif
