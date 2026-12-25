#ifndef __TRNGLTN_TRPZD_QRY_ND__
#define __TRNGLTN_TRPZD_QRY_ND__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
class _TriangulationTrapezoidQueryNode {
  private:
    int queryNodeType;
    int segmentIndex;
    Vector2Dd splitPoint;
    int trapezoidIndex;
    _TriangulationTrapezoidQueryNode *parent;
    _TriangulationTrapezoidQueryNode *leftChild;
    _TriangulationTrapezoidQueryNode *rightChild;

  public:
    _TriangulationTrapezoidQueryNode()
        : queryNodeType(0), segmentIndex(0), splitPoint(), trapezoidIndex(0),
          parent(NULL), leftChild(NULL), rightChild(NULL) {}

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    int locateEndpoint(Vector2Dd *queryPoint, Vector2Dd *otherPoint);

    int getQueryNodeType() const { return queryNodeType; }
    void setQueryNodeType(int value) { queryNodeType = value; }
    int getSegmentIndex() const { return segmentIndex; }
    void setSegmentIndex(int value) { segmentIndex = value; }
    const Vector2Dd &getSplitPoint() const { return splitPoint; }
    Vector2Dd &getSplitPoint() { return splitPoint; }
    void setSplitPoint(const Vector2Dd &value) { splitPoint = value; }
    int getTrapezoidIndex() const { return trapezoidIndex; }
    void setTrapezoidIndex(int value) { trapezoidIndex = value; }
    _TriangulationTrapezoidQueryNode *getParent() const { return parent; }
    void setParent(_TriangulationTrapezoidQueryNode *value) { parent = value; }
    _TriangulationTrapezoidQueryNode *getLeftChild() const { return leftChild; }
    void setLeftChild(_TriangulationTrapezoidQueryNode *value) { leftChild = value; }
    _TriangulationTrapezoidQueryNode *getRightChild() const { return rightChild; }
    void setRightChild(_TriangulationTrapezoidQueryNode *value) { rightChild = value; }
};

#endif
