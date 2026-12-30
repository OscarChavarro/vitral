#ifndef __TRNGLTN_TRPZD_QRY_ND__
#define __TRNGLTN_TRPZD_QRY_ND__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
class _TriangulationTrapezoidQueryNode {
  private:
    int queryNodeType;
    int segmentIndex;
    Vector2Dd splitPoint;
    int trapezoidIndex;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *parentRef;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *leftChildRef;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *rightChildRef;

  public:
    _TriangulationTrapezoidQueryNode()
        : queryNodeType(0), segmentIndex(0), splitPoint(), trapezoidIndex(0),
          parentRef(NULL), leftChildRef(NULL), rightChildRef(NULL) {}

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    /// BORROW: `queryPointRef`, `otherPointRef`: valid during the call; never deleted here.
    int locateEndpoint(Vector2Dd *queryPointRef, Vector2Dd *otherPointRef);

    int getQueryNodeType() const { return queryNodeType; }
    void setQueryNodeType(int value) { queryNodeType = value; }
    int getSegmentIndex() const { return segmentIndex; }
    void setSegmentIndex(int value) { segmentIndex = value; }
    const Vector2Dd &getSplitPoint() const { return splitPoint; }
    Vector2Dd &getSplitPoint() { return splitPoint; }
    void setSplitPoint(const Vector2Dd &value) { splitPoint = value; }
    int getTrapezoidIndex() const { return trapezoidIndex; }
    void setTrapezoidIndex(int value) { trapezoidIndex = value; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setParent(_TriangulationTrapezoidQueryNode *valueRef) { parentRef = valueRef; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getLeftChild() const { return leftChildRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setLeftChild(_TriangulationTrapezoidQueryNode *valueRef) { leftChildRef = valueRef; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getRightChild() const { return rightChildRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setRightChild(_TriangulationTrapezoidQueryNode *valueRef) { rightChildRef = valueRef; }
};

#endif
