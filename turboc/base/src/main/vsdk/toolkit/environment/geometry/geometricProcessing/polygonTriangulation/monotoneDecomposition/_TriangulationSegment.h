#ifndef __TRIANGULATION_SEGMENT__
#define __TRIANGULATION_SEGMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.h"
class _TriangulationSegment {
  private:
    Vector2Dd startPoint;
    Vector2Dd endPoint;
    BOOLEAN inserted;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *startPointQueryNodeRef;
    /// ARENA: node of `_Construct::queryNodes`; deleted in `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *endPointQueryNodeRef;
    int nextSegmentIndex;
    int previousSegmentIndex;

  public:
    const Vector2Dd &getStartPoint() const { return startPoint; }
    Vector2Dd &getStartPoint() { return startPoint; }
    void setStartPoint(const Vector2Dd &value) { startPoint = value; }
    const Vector2Dd &getEndPoint() const { return endPoint; }
    Vector2Dd &getEndPoint() { return endPoint; }
    void setEndPoint(const Vector2Dd &value) { endPoint = value; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getStartPointQueryNode() const { return startPointQueryNodeRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setStartPointQueryNode(_TriangulationTrapezoidQueryNode *valueRef) { startPointQueryNodeRef = valueRef; }
    /// ARENA (return): node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    _TriangulationTrapezoidQueryNode *getEndPointQueryNode() const { return endPointQueryNodeRef; }
    /// ARENA: `valueRef`: node of `_Construct::queryNodes`; deleted in
    /// `_Construct::resetTrapezoidQueryNodes`.
    void setEndPointQueryNode(_TriangulationTrapezoidQueryNode *valueRef) { endPointQueryNodeRef = valueRef; }
    int getNextSegmentIndex() const { return nextSegmentIndex; }
    void setNextSegmentIndex(int value) { nextSegmentIndex = value; }
    int getPreviousSegmentIndex() const { return previousSegmentIndex; }
    void setPreviousSegmentIndex(int value) { previousSegmentIndex = value; }
    BOOLEAN isInserted() const { return inserted; }
    void setInserted(BOOLEAN value) { inserted = value; }
};

#endif
