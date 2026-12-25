#ifndef __PLYHDRL_BNDD_SLD_VRTX__
#define __PLYHDRL_BNDD_SLD_VRTX__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidVertex : public ArrayLinkable {
private:
    int id;
    Vector3Dd position;
    _PolyhedralBoundedSolidHalfEdge* emanatingHalfEdge;
    ColorRgb debugColor;

public:
    _PolyhedralBoundedSolidVertex(const Vector3Dd& position, int id)
        : id(id), position(position), emanatingHalfEdge(0), debugColor(1, 0, 0) {}

    /**
    @return a description of the node, as Java `toString`
    */
    String toString() const;

    int getId() const { return id; }
    void setId(int value) { id = value; }
    const Vector3Dd &getPosition() const { return position; }
    void setPosition(const Vector3Dd &value) { position = value; }
    _PolyhedralBoundedSolidHalfEdge *getEmanatingHalfEdge() const { return emanatingHalfEdge; }
    void setEmanatingHalfEdge(_PolyhedralBoundedSolidHalfEdge *value) { emanatingHalfEdge = value; }
    const ColorRgb &getDebugColor() const { return debugColor; }
    void setDebugColor(const ColorRgb &value) { debugColor = value; }
};

#endif
