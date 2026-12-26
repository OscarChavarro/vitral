#ifndef __SKETCHPAD_DISPLAY_FILE__
#define __SKETCHPAD_DISPLAY_FILE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPointTag.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStroke.h"

/**
What the scope shows: strokes in drawing order, those of the moving parts at
the end, and the points that the pen can find. The same one goes to all the
outputs.
*/
class SketchpadDisplayFile {
  private:
    java::ArrayList<SketchpadStroke> strokes;
    java::ArrayList<SketchpadPointTag> points;
    // Lines behind the solids that are not shown
    java::ArrayList<SketchpadStroke> pickOnly;
    // Tree of expansion: instance, and node of the instance that has it
    java::ArrayList<int> pathInstances;
    java::ArrayList<int> pathParents;
    long movingStart;
    bool truncated;

  public:
    SketchpadDisplayFile() : movingStart(0), truncated(false) {}

    void clear();
    const java::ArrayList<SketchpadStroke> &getStrokes() const { return strokes; }
    java::ArrayList<SketchpadStroke> &getStrokes() { return strokes; }
    const java::ArrayList<SketchpadPointTag> &getPoints() const { return points; }
    java::ArrayList<SketchpadPointTag> &getPoints() { return points; }
    /** @return strokes that no output shows, but the pen finds */
    const java::ArrayList<SketchpadStroke> &getPickOnly() const { return pickOnly; }
    java::ArrayList<SketchpadStroke> &getPickOnly() { return pickOnly; }
    /** @return the index of the first stroke of the moving parts */
    long getMovingStart() const { return movingStart; }
    void setMovingStart(long value) { movingStart = value; }
    /** True when the drawing did not fit in the budget of strokes */
    bool isTruncated() const { return truncated; }
    void setTruncated(bool value) { truncated = value; }

    int addPathNode(int instanceId, int parentNode);
    int findOrAddPathNode(int instanceId, int parentNode);
    /** @return the instances from the current picture to the node */
    java::ArrayList<int> getPath(int node) const;
    /**
    @return what the pen takes with a stroke: the entity, or the instance of
    the current picture that shows it
    */
    int getPickedEntity(const SketchpadStroke &stroke) const;

    /**
    Text of the file with coordinates in thousandths of the scope, for the
    comparison with a stored one.
    */
    java::String toText() const;
};

#endif
