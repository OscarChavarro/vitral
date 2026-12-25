#ifndef __GEOMETRY_TRIANGULATOR__
#define __GEOMETRY_TRIANGULATOR__

class Geometry;
class TriangleMeshGroup;

class GeometryTriangulator {
public:
    /// BORROW: `geometryRef`: valid during the call; never deleted here.
    static bool exportToTriangleMeshGroup(Geometry* geometryRef, TriangleMeshGroup& outGroup);
};

#endif
