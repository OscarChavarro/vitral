#ifndef __VULKAN_GEOMETRY_TYPE__
#define __VULKAN_GEOMETRY_TYPE__

/**
Types of the records of `VulkanGeometryTables`: the values of
`etc/vulkanShaders/geometry/geometryTypes.glsl`, all below 32 because a
pipeline takes the types of its scene as the bits of one word.
*/
class VulkanGeometryType {
  public:
    static const int SPHERE = 0;
    static const int INFINITE_PLANE = 1; // Also PlanarHalfSpace
    static const int TRIANGLE_MESH = 2; // Also the surfaces traced as triangles
    static const int BOX = 3;
    static const int CONE = 4;
    static const int TUBE = 5;
    static const int TORUS = 6;
    static const int QUADRIC = 7;
    static const int PRISM = 8;
    static const int ARROW = 9;
    static const int POLYNOMIAL = 10;
    static const int BLOB = 11;
    static const int HEIGHT_FIELD = 12;
    static const int VOXEL_VOLUME = 13;
    static const int IMPLICIT_SOLID = 14;
    static const int FUNCTIONAL_EXPLICIT = 15;
    static const int SUBDIVIDED_PATCH = 16;
    static const int BICUBIC_PATCH = 17;
    static const int POLYGON_MESH = 18;
    static const int POLYHEDRAL_SOLID = 19;
    static const int EXTRUSION = 20;
    static const int ELEVATION_GRID = 21;
    // Only in the scenes with signed distances
    static const int VOXEL_DISTANCE = 22;
    static const int POLYHEDRAL_DISTANCE = 23;
};

#endif
