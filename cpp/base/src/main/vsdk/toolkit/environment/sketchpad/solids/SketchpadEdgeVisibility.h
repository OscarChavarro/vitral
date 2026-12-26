#ifndef __SKETCHPAD_EDGE_VISIBILITY__
#define __SKETCHPAD_EDGE_VISIBILITY__

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadIntervalSet.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidLineClass.h"

/**
What is seen of an edge of a solid of a scene, whole and without the limits of
the view.
*/
class SketchpadEdgeVisibility {
  private:
    int solid;
    int edge;
    SketchpadSolidLineClass::Value lineClass;
    SketchpadIntervalSet hidden;

  public:
    SketchpadEdgeVisibility() : solid(0), edge(0), lineClass(SketchpadSolidLineClass::HIDDEN) {}
    SketchpadEdgeVisibility(int inSolid, int inEdge, SketchpadSolidLineClass::Value inClass)
        : solid(inSolid), edge(inEdge), lineClass(inClass)
    {
    }

    /** @return its place in `SketchpadSolidScene::getSolids` */
    int getSolid() const { return solid; }
    /** @return its place in `SketchpadPolyhedron::getEdges` */
    int getEdge() const { return edge; }
    /** @return the class of its visible part; HIDDEN if its two faces look away from the eye */
    SketchpadSolidLineClass::Value getLineClass() const { return lineClass; }
    void setLineClass(SketchpadSolidLineClass::Value value) { lineClass = value; }
    const SketchpadIntervalSet &getHidden() const { return hidden; }
    SketchpadIntervalSet &getHidden() { return hidden; }
    SketchpadIntervalSet getVisible() const { return hidden.getComplement(); }
};

#endif
