#ifndef __SKETCHPAD_APPEL_BACKEND__
#define __SKETCHPAD_APPEL_BACKEND__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadEdgeVisibility.h"

class ParallelHiddenLineRenderer;
class SketchpadPolyhedron;
class SketchpadView3;

/**
Hidden lines of the solids of a drawing by Appel's algorithm, with the
renderers of Vitral. It takes any solids, convex or not.

The parts of the edges come from the diagnostics of the renderer, that keep
the edge of each one; the renderer makes from the same parts the lines of its
`Calligraphic2DBuffer`, where the edge is lost.
*/
class SketchpadAppelBackend {
  private:
    /// OWN: deleted in the destructor and in `setNumberOfThreads`; null for the serial renderer.
    ParallelHiddenLineRenderer *parallelRenderer;
    double milliseconds;

    SketchpadAppelBackend(const SketchpadAppelBackend &);
    SketchpadAppelBackend &operator=(const SketchpadAppelBackend &);

  public:
    /** With the serial renderer */
    SketchpadAppelBackend();
    ~SketchpadAppelBackend();

    /** @param count 0 for one for each processor, 1 for the serial renderer */
    void setNumberOfThreads(int count);
    int getNumberOfThreads() const;

    /**
    @param outEdges all the edges of all the solids, in their order
    @param raw false to apply the epsilon policy of the faces that are seen on
    edge (`SketchpadSolidProjection::getSide`): an edge without a face that
    looks to the eye is hidden. The renderer has no tolerance there, and in a
    top view of a box it can give the edges of the bottom as visible, exactly
    behind those of the top. True for its answer without changes
    */
    SketchpadResult compute(const java::ArrayList<SketchpadPolyhedron> &solids, const SketchpadView3 &view,
        java::ArrayList<SketchpadEdgeVisibility> &outEdges, bool raw = false);
    /** @return time of the last `compute`, with the making of the solids for the renderer */
    double getMilliseconds() const { return milliseconds; }
};

#endif
