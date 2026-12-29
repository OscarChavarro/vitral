#ifndef GEOMETRY_TYPES_GLSL
#define GEOMETRY_TYPES_GLSL

// The values of `VulkanGeometryType`: below 32, for GEOMETRY_TYPES
const int GEOMETRY_SPHERE = 0;
const int GEOMETRY_INFINITE_PLANE = 1; // Also PlanarHalfSpace
const int GEOMETRY_TRIANGLE_MESH = 2; // Also the surfaces traced as triangles
const int GEOMETRY_BOX = 3;
const int GEOMETRY_CONE = 4;
const int GEOMETRY_TUBE = 5;
const int GEOMETRY_TORUS = 6;
const int GEOMETRY_QUADRIC = 7;
const int GEOMETRY_PRISM = 8;
const int GEOMETRY_ARROW = 9;
const int GEOMETRY_POLYNOMIAL = 10;
const int GEOMETRY_BLOB = 11;
const int GEOMETRY_HEIGHT_FIELD = 12;
const int GEOMETRY_VOXEL_VOLUME = 13;
const int GEOMETRY_IMPLICIT_SOLID = 14;
const int GEOMETRY_FUNCTIONAL_EXPLICIT = 15;
const int GEOMETRY_SUBDIVIDED_PATCH = 16;
const int GEOMETRY_BICUBIC_PATCH = 17;
const int GEOMETRY_POLYGON_MESH = 18;
const int GEOMETRY_POLYHEDRAL_SOLID = 19;
const int GEOMETRY_EXTRUSION = 20;
const int GEOMETRY_ELEVATION_GRID = 21;
// Only in the scenes with signed distances: the samples of a VoxelVolume, and
// the pseudonormals of a PolyhedralBoundedSolid
const int GEOMETRY_VOXEL_DISTANCE = 22;
const int GEOMETRY_POLYHEDRAL_DISTANCE = 23;

#endif
