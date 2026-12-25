#ifndef __BOUNDING_BOX_PAINTER__
#define __BOUNDING_BOX_PAINTER__


#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class GizmoPrimitiveSink;

/**
Presentations of a bounding box (as given by `Geometry::getMinMax()`:
minimum x, y, z followed by maximum x, y, z), shared by every adapter that
draws them, as one pixel wide segments in the space of the box:

- Its twelve edges (`paintEdges`), in `EDGES_COLOR`.
- The mark of a selected object (`paintSelectionCorners`): the lines at its
  corners built by `SelectionCorners`, in its default color.

Nothing is added for a missing box.

C++ counterpart of Java's `vsdk.toolkit.render.BoundingBoxPainter`.
*/
class BoundingBoxPainter {
public:
    static const ColorRgb EDGES_COLOR;

    /**
    Adds the edges along x, then along y, then along z.
    @param outRef sink receiving the segments
    @param minmaxRef the box
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call; never deleted here.
    static void paintEdges(GizmoPrimitiveSink* outRef, const double* minmaxRef);

    /**
    Adds the edges along x, then along y, then along z, with a color and a
    depth bias.
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param color color of the edges (i.e.
    `RendererConfiguration::getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink::addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call; never deleted here.
    static void paintEdges(GizmoPrimitiveSink* outRef, const double* minmaxRef,
                           const ColorRgb& color, double depthBias);

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners::buildSegments(const double*)`).
    @param outRef sink receiving the segments
    @param minmaxRef the box
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call; never deleted here.
    static void paintSelectionCorners(GizmoPrimitiveSink* outRef,
                                      const double* minmaxRef);

    /**
    Adds the lines of the corners of the selection mark, with a depth bias.
    @param outRef sink receiving the segments
    @param minmaxRef the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink::addSegment`)
    */
    /// BORROW: `outRef`, `minmaxRef`: valid during the call; never deleted here.
    static void paintSelectionCorners(GizmoPrimitiveSink* outRef,
                                      const double* minmaxRef,
                                      double depthBias);

private:
    BoundingBoxPainter();

    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addEdge(GizmoPrimitiveSink* outRef, const ColorRgb& color,
                        double depthBias, double ax, double ay, double az,
                        double bx, double by, double bz);
};

#endif
