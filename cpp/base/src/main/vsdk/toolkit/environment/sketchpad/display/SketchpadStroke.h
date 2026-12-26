#ifndef __SKETCHPAD_STROKE__
#define __SKETCHPAD_STROKE__

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeClass.h"

/**
A straight segment of the display file, in scope coordinates (-1..1), with
the tags that say what it shows.
*/
class SketchpadStroke {
  private:
    double startX;
    double startY;
    double endX;
    double endY;
    double intensity;
    int entityId;
    int pathNode;
    SketchpadStrokeClass::Value strokeClass;
    bool moving;
    // Only of the drawings in space: see `setView`
    int view;
    double depth0;
    double depth1;

  public:
    SketchpadStroke()
        : startX(0.0), startY(0.0), endX(0.0), endY(0.0), intensity(1.0), entityId(0), pathNode(-1),
          strokeClass(SketchpadStrokeClass::NORMAL), moving(false), view(-1), depth0(0.0), depth1(0.0)
    {
    }
    SketchpadStroke(double inStartX, double inStartY, double inEndX, double inEndY, int inEntityId, int inPathNode,
        SketchpadStrokeClass::Value inClass, double inIntensity, bool inMoving)
        : startX(inStartX), startY(inStartY), endX(inEndX), endY(inEndY), intensity(inIntensity), entityId(inEntityId),
          pathNode(inPathNode), strokeClass(inClass), moving(inMoving), view(-1),
          depth0(0.0), depth1(0.0)
    {
    }

    double getStartX() const { return startX; }
    double getStartY() const { return startY; }
    double getEndX() const { return endX; }
    double getEndY() const { return endY; }
    double getIntensity() const { return intensity; }
    /** @return the entity it shows, in its own picture; 0 for the pen */
    int getEntityId() const { return entityId; }
    /** @return the place in the expansion of instances, -1 for the current picture */
    int getPathNode() const { return pathNode; }
    SketchpadStrokeClass::Value getStrokeClass() const { return strokeClass; }
    bool isMoving() const { return moving; }
    /** @return the `SketchpadView3::Kind` where it is, or -1 in a flat picture */
    int getView() const { return view; }
    /** Depth of the ends, linear over the stroke (`SketchpadView3::toImageDepth`) */
    double getDepth0() const { return depth0; }
    double getDepth1() const { return depth1; }
    void setView(int inView, double inDepth0, double inDepth1)
    {
        view = inView;
        depth0 = inDepth0;
        depth1 = inDepth1;
    }

    bool operator==(const SketchpadStroke &other) const
    {
        return startX == other.startX && startY == other.startY && endX == other.endX && endY == other.endY &&
            intensity == other.intensity && entityId == other.entityId && strokeClass == other.strokeClass;
    }
};

#endif
