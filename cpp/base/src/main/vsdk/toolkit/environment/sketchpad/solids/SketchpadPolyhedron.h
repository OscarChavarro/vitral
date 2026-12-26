#ifndef __SKETCHPAD_POLYHEDRON__
#define __SKETCHPAD_POLYHEDRON__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidEdge.h"

/**
A solid taken out of a drawing, with the positions that its points have in a
view of a picture: what the algorithms of visibility work on, so that they
neither read nor change the drawing. The faces are counterclockwise when they
are seen from outside, and their planes are `normal . p = offset` with the
normal to the outside.
*/
class SketchpadPolyhedron {
  private:
    int solidId;
    int instanceId;
    int placement;
    java::ArrayList<int> instancePath;
    bool external;
    java::ArrayList<int> pointIds;
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<int> faceIds;
    java::ArrayList<java::ArrayList<int> > faces;
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<double> offsets;
    java::ArrayList<SketchpadSolidEdge> edges;
    // Its box
    Vector3Dd low;
    Vector3Dd high;
    double scale;

  public:
    explicit SketchpadPolyhedron(int inSolidId = 0);

    int getSolidId() const { return solidId; }
    /** @return the instance of the picture that shows it, or 0 when the solid is in the picture */
    int getInstanceId() const { return instanceId; }
    /** @return a number for each expansion of a picture: the same ids can be in several places */
    int getPlacement() const { return placement; }
    void setInstance(int inInstanceId, int inPlacement) { instanceId = inInstanceId; placement = inPlacement; }
    /** @return the instances from the picture that is seen to the solid; empty in the picture itself */
    const java::ArrayList<int> &getInstancePath() const { return instancePath; }
    void setInstancePath(const java::ArrayList<int> &value) { instancePath = value; }
    bool isExternal() const { return external; }
    void setExternal(bool value) { external = value; }

    int addPoint(int pointId, const Vector3Dd &position);
    void addFace(int faceId, const java::ArrayList<int> &loop);
    void reverseFace(int face);
    /** Planes, scale and edges, after the points and the faces */
    void complete();

    const java::ArrayList<int> &getPointIds() const { return pointIds; }
    const java::ArrayList<Vector3Dd> &getPositions() const { return positions; }
    const java::ArrayList<int> &getFaceIds() const { return faceIds; }
    /** @return for each face, the places of its points in `getPositions` */
    const java::ArrayList<java::ArrayList<int> > &getFaces() const { return faces; }
    const Vector3Dd &getNormal(int face) const { return normals.get(face); }
    double getOffset(int face) const { return offsets.get(face); }
    /** @return the distance to the plane of a face, positive outside */
    double getDistance(int face, const Vector3Dd &point) const
    {
        return normals.get(face).dotProduct(point) - offsets.get(face);
    }
    const java::ArrayList<SketchpadSolidEdge> &getEdges() const { return edges; }
    java::ArrayList<SketchpadSolidEdge> &getEdges() { return edges; }
    const Vector3Dd &getStart(const SketchpadSolidEdge &edge) const { return positions.get(edge.getStart()); }
    const Vector3Dd &getEnd(const SketchpadSolidEdge &edge) const { return positions.get(edge.getEnd()); }
    /** @return true if the box of a segment is nearer than a margin to that of the solid */
    bool isNear(const Vector3Dd &start, const Vector3Dd &end, double margin) const;
    /** @return the diagonal of its box */
    double getScale() const { return scale; }

    /**
    Mean plane of a loop (Newell).
    @param outNormal unitary, or null if the loop has no area
    @return the area
    */
    static double computePlane(const java::ArrayList<Vector3Dd> &positions, const java::ArrayList<int> &loop,
        Vector3Dd &outNormal, double &outOffset);
};

#endif
