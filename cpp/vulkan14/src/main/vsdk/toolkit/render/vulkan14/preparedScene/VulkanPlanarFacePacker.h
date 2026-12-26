#ifndef __VULKAN_PLANAR_FACE_PACKER__
#define __VULKAN_PLANAR_FACE_PACKER__

class PlanarFaceTable;
class VulkanGeometryTables;

/**
Copies a `PlanarFaceTable` to the tables of the device, for
`geometry/planarFaces.glsl`: its rows to the numbers and its kinds to the
integers. It is not a `VulkanGeometryPacker`: the faces are not a `Geometry`
and have no record.
*/
class VulkanPlanarFacePacker {
  public:
    /**
    Appends the table at the current end of the numbers and of the integers:
    the PLANAR_FACE_NUMBERS and PLANAR_FACE_INTEGERS of the shader.
    @param faces closed, in the order of the leaves of their hierarchy
    */
    static void pack(const PlanarFaceTable &faces, VulkanGeometryTables &outTables);
};

#endif
