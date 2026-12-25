#ifndef __PLYHDRL_BNDD_SLD_EDG__
#define __PLYHDRL_BNDD_SLD_EDG__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
class _PolyhedralBoundedSolidHalfEdge;

class _PolyhedralBoundedSolidEdge : public ArrayLinkable {
private:
    _PolyhedralBoundedSolidHalfEdge* rightHalf;
    _PolyhedralBoundedSolidHalfEdge* leftHalf;
    int id;
    ColorRgb debugColor;

public:
    _PolyhedralBoundedSolidEdge();
    int getEndingVertexId() const;
    int getStartingVertexId() const;

    /**
    @return a description of the node, as Java `toString`
    */
    String toString() const;

    _PolyhedralBoundedSolidHalfEdge *getRightHalf() const { return rightHalf; }
    void setRightHalf(_PolyhedralBoundedSolidHalfEdge *value) { rightHalf = value; }
    _PolyhedralBoundedSolidHalfEdge *getLeftHalf() const { return leftHalf; }
    void setLeftHalf(_PolyhedralBoundedSolidHalfEdge *value) { leftHalf = value; }
    int getId() const { return id; }
    void setId(int value) { id = value; }
    const ColorRgb &getDebugColor() const { return debugColor; }
    void setDebugColor(const ColorRgb &value) { debugColor = value; }
};

#endif
