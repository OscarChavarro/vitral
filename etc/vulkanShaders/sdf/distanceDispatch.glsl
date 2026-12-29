#ifndef DISTANCE_DISPATCH_GLSL
#define DISTANCE_DISPATCH_GLSL

#include "sdf/polyhedralDistance.glsl"
#include "sdf/voxelDistance.glsl"

#define FOR_EACH_GEOMETRY_WITHOUT_RAYS(X) \
    X(GEOMETRY_VOXEL_DISTANCE, voxelDistance) \
    X(GEOMETRY_POLYHEDRAL_DISTANCE, polyhedralDistance)

#include "geometry/geometryDispatch.glsl"
#include "sdf/arrowDistance.glsl"
#include "sdf/blobDistance.glsl"
#include "sdf/boxDistance.glsl"
#include "sdf/coneDistance.glsl"
#include "sdf/heightFieldDistance.glsl"
#include "sdf/infinitePlaneDistance.glsl"
#include "sdf/polynomialSurfaceDistance.glsl"
#include "sdf/prismDistance.glsl"
#include "sdf/quadricSurfaceDistance.glsl"
#include "sdf/sphereDistance.glsl"
#include "sdf/torusDistance.glsl"
#include "sdf/tubeDistance.glsl"

// The contract of the distance modules. Each solid of the CPU with a signed
// distance (`Geometry::signedDistance`) has here a module, that reads the same
// tables as its geometry module and offers, in local coordinates:
//
//   real xxxSignedDistance(GeometryRecord g, rvec3 p)
//       distance to the surface, or less; negative inside
//   int xxxNearestElement(GeometryRecord g, rvec3 p)
//       for a point of the surface, the `GeometryHit::element` that
//       xxxSurfaceDetail needs
//
// and the ones with a field f, whose solid is f < 0, also
//
//   real xxxField(GeometryRecord g, rvec3 p)
//   rvec3 xxxFieldGradient(GeometryRecord g, rvec3 p)
//   rvec2 xxxFieldBounds(GeometryRecord g, rvec3 center, real radius, real slope)
//       largest length of the gradient in a ball, and largest change of the
//       gradient by unit of distance ([KALR1989], see `LipschitzField`);
//       `slope` is the length of the gradient at the center
//   rvec2 xxxEncloseField(GeometryRecord g, IntervalVector p)
//   IntervalVector xxxEncloseGradient(GeometryRecord g, IntervalVector p)
//       all their values in a box ([MITC1990], see `IntervalField`)
//   rvec3 xxxSampleSegment(GeometryRecord g, rvec3 o, rvec3 d, real t, real size)
//       a function with the sign and the surface of the field, at o + t d, and
//       the limits of its derivative by t in [t, t + size] ([GALI2020], section
//       3.2, see `LipschitzField::sampleSegment`)
//
// The compilers of the drivers expand each call, and these functions have all
// the solids inside: the marching calls each of them from one place only.

#define FOR_EACH_FIELD(X) \
    X(GEOMETRY_SPHERE, sphere) \
    X(GEOMETRY_INFINITE_PLANE, infinitePlane) \
    X(GEOMETRY_QUADRIC, quadricSurface) \
    X(GEOMETRY_POLYNOMIAL, polynomialSurface) \
    X(GEOMETRY_BLOB, blob)

#define FOR_EACH_DISTANCE(X) \
    FOR_EACH_FIELD(X) \
    X(GEOMETRY_BOX, box) \
    X(GEOMETRY_CONE, cone) \
    X(GEOMETRY_TUBE, tube) \
    X(GEOMETRY_TORUS, torus) \
    X(GEOMETRY_ARROW, arrow) \
    X(GEOMETRY_PRISM, prism) \
    X(GEOMETRY_HEIGHT_FIELD, heightField) \
    FOR_EACH_GEOMETRY_WITHOUT_RAYS(X)

real geometrySignedDistance(int geometry, rvec3 p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##SignedDistance(g, p); break;
      FOR_EACH_DISTANCE(CASE)
#undef CASE
    }
    return REAL_MAX;
}

int geometryNearestElement(int geometry, rvec3 p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##NearestElement(g, p); break;
      FOR_EACH_DISTANCE(CASE)
#undef CASE
    }
    return 0;
}

bool hasField(int geometry)
{
    switch ( geometryRecords[geometry].type ) {
#define CASE(TYPE, NAME) \
      case TYPE: return true;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return false;
}

real geometryField(int geometry, rvec3 p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##Field(g, p); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return REAL_MAX;
}

rvec3 geometryFieldGradient(int geometry, rvec3 p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##FieldGradient(g, p); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return rvec3(0);
}

rvec2 geometryFieldBounds(int geometry, rvec3 center, real radius, real slope)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##FieldBounds(g, center, radius, slope); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return rvec2(REAL_MAX);
}

rvec3 geometrySampleSegment(int geometry, rvec3 o, rvec3 d, real t, real size)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##SampleSegment(g, o, d, t, size); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return rvec3(REAL_MAX, real(0), real(0));
}

rvec2 geometryEncloseField(int geometry, IntervalVector p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##EncloseField(g, p); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return rvec2(-REAL_MAX, REAL_MAX);
}

IntervalVector geometryEncloseGradient(int geometry, IntervalVector p)
{
    GeometryRecord g = geometryRecords[geometry];
    switch ( g.type ) {
#define CASE(TYPE, NAME) \
      case TYPE: if ( hasGeometryType(TYPE) ) return NAME##EncloseGradient(g, p); break;
      FOR_EACH_FIELD(CASE)
#undef CASE
    }
    return IntervalVector(rvec2(-REAL_MAX, REAL_MAX), rvec2(-REAL_MAX, REAL_MAX), rvec2(-REAL_MAX, REAL_MAX));
}

#endif
