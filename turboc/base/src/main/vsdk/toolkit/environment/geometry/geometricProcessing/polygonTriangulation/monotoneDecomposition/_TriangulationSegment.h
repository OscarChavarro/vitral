#ifndef __TRIANGULATION_SEGMENT__
#define __TRIANGULATION_SEGMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.h"
class _TriangulationSegment {
  private:
    Vector2Dd startPoint;
    Vector2Dd endPoint;
    BOOLEAN inserted;
    _TriangulationTrapezoidQueryNode *startPointQueryNode;
    _TriangulationTrapezoidQueryNode *endPointQueryNode;
    int nextSegmentIndex;
    int previousSegmentIndex;

  public:
    const Vector2Dd &getStartPoint() const { return startPoint; }
    Vector2Dd &getStartPoint() { return startPoint; }
    void setStartPoint(const Vector2Dd &value) { startPoint = value; }
    const Vector2Dd &getEndPoint() const { return endPoint; }
    Vector2Dd &getEndPoint() { return endPoint; }
    void setEndPoint(const Vector2Dd &value) { endPoint = value; }
    _TriangulationTrapezoidQueryNode *getStartPointQueryNode() const { return startPointQueryNode; }
    void setStartPointQueryNode(_TriangulationTrapezoidQueryNode *value) { startPointQueryNode = value; }
    _TriangulationTrapezoidQueryNode *getEndPointQueryNode() const { return endPointQueryNode; }
    void setEndPointQueryNode(_TriangulationTrapezoidQueryNode *value) { endPointQueryNode = value; }
    int getNextSegmentIndex() const { return nextSegmentIndex; }
    void setNextSegmentIndex(int value) { nextSegmentIndex = value; }
    int getPreviousSegmentIndex() const { return previousSegmentIndex; }
    void setPreviousSegmentIndex(int value) { previousSegmentIndex = value; }
    BOOLEAN isInserted() const { return inserted; }
    void setInserted(BOOLEAN value) { inserted = value; }
};

#endif
