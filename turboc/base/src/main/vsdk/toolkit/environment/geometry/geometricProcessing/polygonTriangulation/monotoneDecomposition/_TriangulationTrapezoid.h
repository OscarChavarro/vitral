#ifndef __TRIANGULATION_TRAPEZOID__
#define __TRIANGULATION_TRAPEZOID__

#include <stddef.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
class _TriangulationTrapezoidQueryNode;

class _TriangulationTrapezoid {
  public:
    _TriangulationTrapezoid()
        : leftSegmentIndex(0), rightSegmentIndex(0), upperPoint(), lowerPoint(), upperLeftTrapezoidIndex(0), upperRightTrapezoidIndex(0), lowerLeftTrapezoidIndex(0), lowerRightTrapezoidIndex(0),
          sinkNodeRef(NULL), savedUpperNeighborIndex(0), savedUpperNeighborSide(0), status(1) {}
    int insidePolygon();
  private:
    int leftSegmentIndex;
    int rightSegmentIndex;
    Vector2Dd upperPoint;
    Vector2Dd lowerPoint;
    int upperLeftTrapezoidIndex;
    int upperRightTrapezoidIndex;
    int lowerLeftTrapezoidIndex;
    int lowerRightTrapezoidIndex;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *sinkNodeRef;
    int savedUpperNeighborIndex;
    int savedUpperNeighborSide;
    int status;

  public:
    int getLeftSegmentIndex() const { return leftSegmentIndex; }
    void setLeftSegmentIndex(int value) { leftSegmentIndex = value; }
    int getRightSegmentIndex() const { return rightSegmentIndex; }
    void setRightSegmentIndex(int value) { rightSegmentIndex = value; }
    const Vector2Dd &getUpperPoint() const { return upperPoint; }
    Vector2Dd &getUpperPoint() { return upperPoint; }
    void setUpperPoint(const Vector2Dd &value) { upperPoint = value; }
    const Vector2Dd &getLowerPoint() const { return lowerPoint; }
    Vector2Dd &getLowerPoint() { return lowerPoint; }
    void setLowerPoint(const Vector2Dd &value) { lowerPoint = value; }
    int getUpperLeftTrapezoidIndex() const { return upperLeftTrapezoidIndex; }
    void setUpperLeftTrapezoidIndex(int value) { upperLeftTrapezoidIndex = value; }
    int getUpperRightTrapezoidIndex() const { return upperRightTrapezoidIndex; }
    void setUpperRightTrapezoidIndex(int value) { upperRightTrapezoidIndex = value; }
    int getLowerLeftTrapezoidIndex() const { return lowerLeftTrapezoidIndex; }
    void setLowerLeftTrapezoidIndex(int value) { lowerLeftTrapezoidIndex = value; }
    int getLowerRightTrapezoidIndex() const { return lowerRightTrapezoidIndex; }
    void setLowerRightTrapezoidIndex(int value) { lowerRightTrapezoidIndex = value; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getSinkNode() const { return sinkNodeRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setSinkNode(_TriangulationTrapezoidQueryNode *valueRef) { sinkNodeRef = valueRef; }
    int getSavedUpperNeighborIndex() const { return savedUpperNeighborIndex; }
    void setSavedUpperNeighborIndex(int value) { savedUpperNeighborIndex = value; }
    int getSavedUpperNeighborSide() const { return savedUpperNeighborSide; }
    void setSavedUpperNeighborSide(int value) { savedUpperNeighborSide = value; }
    int getStatus() const { return status; }
    void setStatus(int value) { status = value; }
};

#endif
