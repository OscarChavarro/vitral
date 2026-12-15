#ifndef __DOOM_MAP_LINE_PAINTER__
#define __DOOM_MAP_LINE_PAINTER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Camera;
class CameraRaySampler;
class DoomMapLineFrame;
class DoomMapVertexColumn;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents lines of a map of the Doom engine, which are upright frames of its 3D model (DoomMapLineFrame): a yellow line
at each height, and one at each end of the frame, from the lowest height to the highest one. Seen from above a frame is
one yellow line.

Each line of a frame is a quadrilateral that faces the camera, so that it has a thickness, which is the same in pixels
at any distance: WIDTH, or EMPHASIZED_WIDTH for a line drawn alone, which also has the numbers of its two vertices in
yellow beyond its ends.

The backends that draw the lists are the `DoomMapLineRenderer`s of each adapter (`OpenGL4DoomMapLineRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomMapLinePainter`.
*/
class DoomMapLinePainter {
public:
    /// The thickness of a line, in pixels
    static constexpr double WIDTH = 3.0;
    static constexpr double EMPHASIZED_WIDTH = 6.0;
    static constexpr int FONT_SIZE = 22;
    /// The distance from an end of the line to the number of its vertex, in pixels
    static constexpr double LABEL_GAP = 10.0;

private:
    DoomMapLinePainter();

    static Vector3Dd pointOf(const DoomMapVertexColumn& column, int height);

    /**
    Adds the two triangles of the quadrilateral of a segment: its ends moved
    to both sides across the direction of the view. Its part behind the near
    plane of a perspective camera is left out, and a segment seen along its
    direction has no quadrilateral.
    */
    static void addLine(java::ArrayList<Vector3Dd>* triangles,
                        const Vector3Dd& start, const Vector3Dd& end,
                        const CameraRaySampler& view, double near,
                        double width);

    /**
    Without a direction the number goes over the end
    */
    static void addLabel(Gizmo2DDrawList* out, int vertex,
                         const Vector3Dd& pixel, const Vector3Dd& outwards,
                         const InputGizmo2DPainter::TextMeasurer* measurer);

public:
    /**
    Adds the quadrilaterals of some frames, as one list of triangles.
    @param out list that receives the triangles, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param emphasized whether the lines are thicker, as a line alone is
    */
    static void paintFrames(Gizmo3DDrawList* out,
                            const java::ArrayList<DoomMapLineFrame>& frames,
                            const Camera* camera, bool emphasized);

    /**
    Adds the numbers of the two vertices of a frame, each one beyond its end
    of the highest line of the frame, or nothing for an end that is out of the
    view.
    @param out list that receives the labels, in pixels of the viewport from
    its upper left corner
    @param camera the camera that shows the map, with its vectors updated
    @param measurer the measurer of the texts of the adapter
    */
    static void paintLabels(Gizmo2DDrawList* out, const DoomMapLineFrame& frame,
                            Camera* camera,
                            const InputGizmo2DPainter::TextMeasurer* measurer);
};

#endif
