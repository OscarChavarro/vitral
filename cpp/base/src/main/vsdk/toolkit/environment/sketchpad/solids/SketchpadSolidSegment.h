#ifndef __SKETCHPAD_SOLID_SEGMENT__
#define __SKETCHPAD_SOLID_SEGMENT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidLineClass.h"

/**
A line of a drawing of solids, in view coordinates (-1..1), with the entities
that it shows.
*/
class SketchpadSolidSegment {
  private:
    double startU;
    double startV;
    double endU;
    double endV;
    double start;
    double end;
    SketchpadSolidLineClass::Value lineClass;
    int lineId;
    int solidId;
    int instanceId;
    int startPointId;
    int endPointId;
    // In the space of the picture that is seen
    Vector3Dd startPosition;
    Vector3Dd endPosition;
    java::ArrayList<int> instancePath;

  public:
    SketchpadSolidSegment()
        : startU(0.0), startV(0.0), endU(0.0), endV(0.0), start(0.0), end(0.0),
          lineClass(SketchpadSolidLineClass::HIDDEN),
          lineId(0), solidId(0), instanceId(0), startPointId(0), endPointId(0)
    {
    }

    double getStartU() const { return startU; }
    double getStartV() const { return startV; }
    double getEndU() const { return endU; }
    double getEndV() const { return endV; }
    void setEnds(double inStartU, double inStartV, double inEndU, double inEndV)
    {
        startU = inStartU;
        startV = inStartV;
        endU = inEndU;
        endV = inEndV;
    }
    /** Part of the edge that is shown, from 0 in its start point to 1 in its end point */
    double getStart() const { return start; }
    double getEnd() const { return end; }
    void setRange(double inStart, double inEnd) { start = inStart; end = inEnd; }
    SketchpadSolidLineClass::Value getLineClass() const { return lineClass; }
    void setLineClass(SketchpadSolidLineClass::Value value) { lineClass = value; }

    /** @return the LINE3 of the edge, or the SOLID3 if it has no line; for `SketchpadStroke::getEntityId` */
    int getEntityId() const { return lineId != 0 ? lineId : solidId; }
    /** @return the LINE3 of the edge, or 0 */
    int getLineId() const { return lineId; }
    int getSolidId() const { return solidId; }
    /** @return the instance of the picture that shows the solid, or 0 */
    int getInstanceId() const { return instanceId; }
    /** @return the instances from the picture that is seen to the solid */
    const java::ArrayList<int> &getInstancePath() const { return instancePath; }
    void setInstancePath(const java::ArrayList<int> &value) { instancePath = value; }
    /** Ends of the part, in the space of the picture that is seen */
    const Vector3Dd &getStartPosition() const { return startPosition; }
    const Vector3Dd &getEndPosition() const { return endPosition; }
    void setPositions(const Vector3Dd &start3, const Vector3Dd &end3) { startPosition = start3; endPosition = end3; }
    int getStartPointId() const { return startPointId; }
    int getEndPointId() const { return endPointId; }
    void setEntities(int inLineId, int inSolidId, int inInstanceId, int inStartPointId, int inEndPointId)
    {
        lineId = inLineId;
        solidId = inSolidId;
        instanceId = inInstanceId;
        startPointId = inStartPointId;
        endPointId = inEndPointId;
    }
};

#endif
