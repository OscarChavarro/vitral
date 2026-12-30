#ifndef __VULKAN_POLYGON_TABLE__
#define __VULKAN_POLYGON_TABLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class VulkanGeometryTables;

/**
List of planar polygons with holes, for the packers of the geometries that
`polygonMesh.glsl` traces: `beginFace`, then `beginLoop` and its vertices for
each contour of the face, and at the end `write`.
*/
class VulkanPolygonTable {
  public:
    // What a loop that contains the point does with the state of the ones
    // before it: the values of POLYGON_EMPTY... in polygonMesh.glsl
    static const int EMPTY = 0;
    static const int FULL = 1;
    static const int PARITY = 2;

  private:
    static const int FACE_INTEGERS = 3;
    static const int FACE_NUMBERS = 7;
    static const int LOOP_SIZE = 3;
    static const int VERTEX_SIZE = 8;

    bool hasNormals;
    bool hasCoordinates;
    // Places are from the first loop and the first vertex until `write`
    java::ArrayList<int> faces;
    java::ArrayList<double> faceNumbers;
    java::ArrayList<int> loops;
    java::ArrayList<double> vertices;
    java::ArrayList<double> boxes;
    Vector3Dd facePoint;

  public:
    /** @param inHasNormals, inHasCoordinates attributes of the vertices */
    VulkanPolygonTable(bool inHasNormals, bool inHasCoordinates);

    /**
    @param normal unit normal of the plane of the face
    @param point a point of that plane, near the face
    @param tolerance distance to a border under which a point is of the face
    */
    void beginFace(const Vector3Dd &normal, const Vector3Dd &point, double tolerance);
    void beginLoop(int rule);
    void addVertex(const Vector3Dd &position);
    void addVertex(
        const Vector3Dd &position, const Vector3Dd &normal, const Vector2Dd &coordinates);
    void write(VulkanGeometryTables &tables) const;
};

#endif
