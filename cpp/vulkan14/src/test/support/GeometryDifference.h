#ifndef __GEOMETRY_DIFFERENCE__
#define __GEOMETRY_DIFFERENCE__

#include "java/util/ArrayList.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Geometry;
class SimpleBody;
class VulkanGeometryQueries;
class VulkanPreparedScene;

/**
Differential test of a GLSL geometry module: the same rays and points for the
module, in double and in single precision, and for the C++ class it follows.

The rays are the ones where intersections go wrong: from far, from inside,
from a point of the surface, parallel to the axes, and almost tangent.
A few rays of a set may differ, those closer to a silhouette or an edge than
the arithmetic resolves; the limits below bound how many.
*/
class GeometryDifference {
  public:
    // Data of a hit that the class does not give, or gives without meaning
    static const int WITHOUT_TEXTURE_COORDINATES = 1;
    static const int WITHOUT_TANGENT = 2;
    // The class has no interior: no crossings nor point classification
    static const int SURFACE = 4;
    static const int RAYS = 6000;

  private:

    const char *name;
    int flags;
    bool isDoublePrecision;
    java::Random random;
    java::ArrayList<double> queries;
    // Allowed error of a value, fraction of rays that may pass it, and
    // distance that a ray advances before its first hit
    double tolerance;
    double allowedFraction;
    double minimumDistance;

    GeometryDifference(const char *inName, int inFlags, bool inIsDoublePrecision);

    double uniform(double minimum, double maximum);
    Vector3Dd randomDirection();
    void addQuery(const Vector3Dd &origin, const Vector3Dd &direction, double tMin, double tMax);
    void createRays(const Vector3Dd &center, double radius, int count);
    bool differs(double a, double b, double scale) const;
    void report(const char *what, long int different, long int total) const;

    void compareHits(java::ArrayList<SimpleBody *> &bodies, VulkanGeometryQueries &device);
    void compareSolid(const Geometry &geometry, int record, VulkanGeometryQueries &device);
    static void runBothPrecisions(const char *name, java::ArrayList<SimpleBody *> &bodies,
        const Geometry *geometry, int flags, double allowedFraction, int rays);

  public:
    /**
    Tests a geometry alone and in a rotated, scaled and translated body.
    @param geometry it is deleted at the end
    @param allowedFraction rays that may differ in single precision; the
    limit in double precision is the tenth part
    */
    static void check(const char *name, Geometry *geometry, int flags,
        double allowedFraction = 0.01);
    /**
    The hits of a body of any kind; it is deleted at the end
    @param rays fewer ones for the bodies that take the CPU milliseconds a ray
    */
    static void checkBody(const char *name, SimpleBody *body, int flags,
        double allowedFraction = 0.01, int rays = RAYS);
};

#endif
