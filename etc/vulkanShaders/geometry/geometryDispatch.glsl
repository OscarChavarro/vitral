#ifndef GEOMETRY_DISPATCH_GLSL
#define GEOMETRY_DISPATCH_GLSL

#include "geometry/arrow.glsl"
#include "geometry/bicubicPatch.glsl"
#include "geometry/blob.glsl"
#include "geometry/box.glsl"
#include "geometry/cone.glsl"
#include "geometry/heightField.glsl"
#include "geometry/infinitePlane.glsl"
#include "geometry/polygonMesh.glsl"
#include "geometry/polynomialSurface.glsl"
#include "geometry/prism.glsl"
#include "geometry/quadricSurface.glsl"
#include "geometry/sphere.glsl"
#include "geometry/subdividedPatch.glsl"
#include "geometry/torus.glsl"
#include "geometry/triangleMesh.glsl"
#include "geometry/tube.glsl"
#include "geometry/voxelVolume.glsl"

// One switch over the type of the geometry for each question. MODULE(X) is
// expanded for every module, and SOLID(X) for the ones that are solids.

#define FOR_EACH_SOLID(X) \
    X(GEOMETRY_SPHERE, sphere) \
    X(GEOMETRY_INFINITE_PLANE, infinitePlane) \
    X(GEOMETRY_BOX, box) \
    X(GEOMETRY_CONE, cone) \
    X(GEOMETRY_TUBE, tube) \
    X(GEOMETRY_QUADRIC, quadricSurface) \
    X(GEOMETRY_PRISM, prism) \
    X(GEOMETRY_POLYNOMIAL, polynomialSurface) \
    X(GEOMETRY_BLOB, blob) \
    X(GEOMETRY_HEIGHT_FIELD, heightField)

#define FOR_EACH_GEOMETRY(X) \
    FOR_EACH_SOLID(X) \
    X(GEOMETRY_TRIANGLE_MESH, triangleMesh) \
    X(GEOMETRY_TORUS, torus) \
    X(GEOMETRY_ARROW, arrow) \
    X(GEOMETRY_SUBDIVIDED_PATCH, subdividedPatch) \
    X(GEOMETRY_BICUBIC_PATCH, bicubicPatch) \
    X(GEOMETRY_POLYGON_MESH, polygonMesh) \
    X(GEOMETRY_VOXEL_VOLUME, voxelVolume)

// Modules with only a xxxSurfaceDetail, whose hits come from raymarching:
// `sdf/distanceDispatch.glsl` defines them before this file
#ifndef FOR_EACH_GEOMETRY_WITHOUT_RAYS
#define FOR_EACH_GEOMETRY_WITHOUT_RAYS(X)
#endif

bool geometryIntersectClosest(int geometry, rvec3 o, rvec3 d, real tMin, real tMax, inout GeometryHit hit)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: return hasGeometryType(TYPE) && NAME##IntersectClosest(g, o, d, tMin, tMax, hit);
      FOR_EACH_GEOMETRY(CASE)
#undef CASE
    }
    return false;
}

bool geometryIntersectAny(int geometry, rvec3 o, rvec3 d, real tMin, real tMax)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: return hasGeometryType(TYPE) && NAME##IntersectAny(g, o, d, tMin, tMax);
      FOR_EACH_GEOMETRY(CASE)
#undef CASE
    }
    return false;
}

bool geometryCollectCrossings(int geometry, rvec3 o, rvec3 d, real tMin)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: return hasGeometryType(TYPE) && NAME##CollectCrossings(g, o, d, tMin);
      FOR_EACH_SOLID(CASE)
#undef CASE
    }
    return false;
}

int geometryClassify(int geometry, rvec3 p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: return hasGeometryType(TYPE) ? NAME##Classify(g, p) : CLASSIFY_OUTSIDE;
      FOR_EACH_SOLID(CASE)
#undef CASE
    }
    return CLASSIFY_OUTSIDE;
}

void geometrySurfaceDetail(int geometry, rvec3 o, rvec3 d, GeometryHit hit, inout SurfaceDetail detail)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) NAME##SurfaceDetail(g, o, d, hit, detail); break;
      FOR_EACH_GEOMETRY(CASE)
      FOR_EACH_GEOMETRY_WITHOUT_RAYS(CASE)
#undef CASE
    }
}

#endif
