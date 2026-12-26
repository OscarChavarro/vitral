#ifndef __SKETCHPAD_SOLID_DRAWING__
#define __SKETCHPAD_SOLID_DRAWING__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadEdgeVisibility.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidSegment.h"

class SketchpadAppelBackend;
class SketchpadSolidScene;
class SketchpadView3;

/**
The lines of a scene of solids in a view: visible ones, and hidden ones if
they are wanted. An edge that two modules share is drawn once.
*/
class SketchpadSolidDrawing {
  private:
    java::ArrayList<SketchpadSolidSegment> segments;
    long revision;
    double milliseconds;
    java::String problem;

    void addPart(const SketchpadSolidSegment &tags, const SketchpadSolidScene &scene,
        const SketchpadEdgeVisibility &edge, const SketchpadView3 &view, const SketchpadIntervalSet &parts,
        SketchpadSolidLineClass::Value lineClass);

  public:
    SketchpadSolidDrawing() : revision(-1), milliseconds(0.0) {}

    /** Makes the segments from the visibility of the edges, of any of the two algorithms */
    void build(const SketchpadSolidScene &scene, const SketchpadView3 &view,
        const java::ArrayList<SketchpadEdgeVisibility> &edges, bool hiddenIncluded);
    /** The same with Appel's algorithm; if it fails there are no segments, and `getProblem` says why */
    void build(const SketchpadSolidScene &scene, const SketchpadView3 &view, SketchpadAppelBackend &backend,
        bool hiddenIncluded);

    const java::ArrayList<SketchpadSolidSegment> &getSegments() const { return segments; }
    /** @return the number that was given with the scene, or -1 */
    long getRevision() const { return revision; }
    void setRevision(long value) { revision = value; }
    /** @return the time of Appel's algorithm */
    double getMilliseconds() const { return milliseconds; }
    const java::String &getProblem() const { return problem; }
};

#endif
