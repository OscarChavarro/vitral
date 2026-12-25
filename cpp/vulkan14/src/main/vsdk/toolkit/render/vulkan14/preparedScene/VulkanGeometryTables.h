#ifndef __VULKAN_GEOMETRY_TABLES__
#define __VULKAN_GEOMETRY_TABLES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/computeRayTracing/VulkanBvhNode.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanBodyRecord.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryRecord.h"

class BinnedSahHierarchy;
class Matrix4x4d;
class Vector3Dd;

/**
The tables of numbers that the geometry modules of `etc/vulkanShaders/geometry`
read (see `geometryTables.glsl`): the image of a scene on the device, before
it is copied there. They hold no pointers and no Vulkan objects.

The packer of a geometry (`VulkanGeometryPacker`) opens a record with
`beginGeometry` and appends its data. The numbers are kept in double
precision; `VulkanSceneBuffers` copies them in the precision of the shaders.
*/
class VulkanGeometryTables {
  private:
    java::ArrayList<double> numbers;
    java::ArrayList<int32_t> integers;
    java::ArrayList<VulkanGeometryRecord> geometries;
    java::ArrayList<VulkanBvhNode> nodes;
    java::ArrayList<VulkanBodyRecord> bodies;
    uint32_t geometryTypes;

  public:
    VulkanGeometryTables();

    void clear();

    /**
    Opens the record of a geometry: its data begins at the current end of
    both tables, and it has no hierarchy.
    @return the index of the record
    */
    int beginGeometry(int type);
    /** Removes the records from `geometry` on, after a packer that failed */
    void removeGeometriesFrom(int geometry);

    int addNumber(double value);
    /** @return the index of the first of its three numbers */
    int addVector(const Vector3Dd &value);
    int addInteger(int value);
    void setInteger(int index, int value);
    /** @return the index of the first of the 24 numbers of a placement */
    int addPlacement(const Matrix4x4d &forward, const Matrix4x4d &inverse);
    /**
    Appends a hierarchy, with its boxes rounded outward.
    @param firstEntry value added to the first entry of each leaf: the place
    of the entries of the hierarchy in the table that they index
    @return the index of its root
    */
    int addHierarchy(const BinnedSahHierarchy &hierarchy, int firstEntry);
    void setHierarchy(int geometry, int root);
    int addBody(const VulkanBodyRecord &body);
    void setBody(int index, const VulkanBodyRecord &body);

    const java::ArrayList<double> &getNumbers() const;
    const java::ArrayList<int32_t> &getIntegers() const;
    const java::ArrayList<VulkanGeometryRecord> &getGeometries() const;
    const java::ArrayList<VulkanBvhNode> &getNodes() const;
    const java::ArrayList<VulkanBodyRecord> &getBodies() const;
    /** Bit `1 << type` of each type that has a record */
    uint32_t getGeometryTypes() const;
};

#endif
