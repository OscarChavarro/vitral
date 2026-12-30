#ifndef __DOOM_EXAMPLE_DOOM_MAP_LINE_SEGMENT_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_LINE_SEGMENT_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomBspLineSegmentElevationRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomMapLineRenderer.h"
#include "viewer/DoomMapLeafViewer.h"

class Camera;
class DoomBspLineSegmentElevation;
class DoomMap;
class DoomMapLinePicker;
class DoomMapMedia;
class DoomMapScene;
class OpenGL4DoomImageRenderer;
class RendererConfiguration;

/**
The line segments of the BSP of a map of the Doom engine (its segs) in the scene of the map that `DoomMapViewer` shows.
A line segment is the part of a side of a line that bounds a leaf of the BSP, so it is shown inside its leaf, with the
viewer of the leaves (`DoomMapLeafViewer`): the leaf with its surfaces among the wires of the rest of the map, its walls
and its openings, and its table in the upper left corner, where the row of the line segment is white. Over it the line
segment is an oriented edge (`DoomMapLineSideFrame::ofLineSegment`), drawn wide with its mark into the leaf and the
numbers of its vertices (`OpenGL4DoomMapLineRenderer`), and its wall is seen from the front in the upper right corner:
the wall of the whole side of its line, as the viewer of the sides shows it, with the span of the line segment framed in
white, the rest of the wall under a veil and the cuts of the BSP in cyan (`DoomBspLineSegmentElevation`, with
`OpenGL4DoomBspLineSegmentElevationRenderer`). With all of them selected it draws the whole map with its surfaces and
every line segment over it as an oriented edge, without the numbers of the vertices.

The plan view frames the leaf of the selected line segment, or the whole map. `pick` finds the line segment under the
pointer: in the plan view, the one of the side of the nearest line where the pointer is (`DoomMapLinePicker::pickSide`
and `DoomMap::findLineSegment`), or the one of the other side of the line when that one is selected; at the eyes of the
player, the one of the wall that is seen (`DoomMapWallPicker::pickLineSegment`).

C++ port of TypeScript's `DoomMapLineSegmentViewer`.
C++ port note: the edges of all the line segments are an empty list before they are made, the edge of the selected one
is a list of one, and the elevation and the picker are owned.
*/
class DoomMapLineSegmentViewer
{
  private:
    static constexpr int NONE = -2;
    static constexpr int ALL = -1;

    DoomMapLeafViewer leaves;
    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomMapLineRenderer edgeRenderer;
    OpenGL4DoomBspLineSegmentElevationRenderer elevationRenderer;
    const DoomMap *map;
    const DoomMapMedia *media;
    /// The oriented edges of the line segments, made the first time all of them are selected, or empty before
    java::ArrayList<DoomMapLineSideFrame> edges;
    int selected;
    /// The edge of the selected line segment, or empty, and its wall in the HUD, or null
    java::ArrayList<DoomMapLineSideFrame> selectedEdge;
    DoomBspLineSegmentElevation *elevation;
    /// The finder of lines, made the first time the user picks a line segment in the plan view, or null
    DoomMapLinePicker *picker;
    /// An edge that only the 3D model has, picked last, with a note, when hasNote
    DoomMapLinePick noted;
    bool hasNote;

    DoomMapLineSegmentViewer(const DoomMapLineSegmentViewer &other);
    DoomMapLineSegmentViewer &operator=(const DoomMapLineSegmentViewer &other);

  public:
    DoomMapLineSegmentViewer();
    ~DoomMapLineSegmentViewer();

    /**
    Takes the line segments of a map, none of them selected. The map, its media and its images must outlive the
    selection
    @param inImages the images of the map, as its renderer has them
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages);

    void selectAllLineSegments();

    /**
    Selects only a line segment, by its index among the line segments of the map; one out of them, or that no leaf has,
    selects none
    */
    void selectLineSegment(int index);

    void unselectAll();

    bool hasSelection() const;

    /**
    Whether a line segment, or all of them with -1, is what is selected
    */
    bool isSelected(int lineSegment) const;

    /**
    Whether the leaves of the line segments are drawn, so that this viewer draws the map
    */
    bool drawsTheMap() const;

    /**
    The wall of the selected line segment in the HUD, or null
    */
    const DoomBspLineSegmentElevation *getElevation() const;

    /**
    Whether a wall of the selected leaves scrolls
    */
    bool hasScrollingSurfaces() const;

    /**
    Whether an image of the selected leaves is animated
    */
    bool hasAnimatedImages() const;

    /**
    The line segment under a pixel; in the plan view an edge that only the 3D model has gets a note beside it instead,
    until the next call
    @param scene gives the surfaces of the map, asked for once
    @param atTheEyes whether the camera is at the eyes of the player
    @return the index of the line segment among the line segments of the map, or -1 for none
    */
    int pick(Camera *camera, const DoomMapScene &scene, double x, double y, bool atTheEyes);

    /**
    Puts a camera over the leaf of the selected line segment, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with the leaves of the selected line segments, as the viewer of the leaves does. PRE: an OpenGL 4
    context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawMap(Camera *camera, const RendererConfiguration &quality, int tic);

    /**
    Draws the selected line segments over what was drawn before: one inside the figure of its leaf, or all of them.
    PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, bool overTheScene);

    /**
    Draws the wall of the selected line segment in the upper right corner of the viewport, or nothing. PRE: an OpenGL
    4 context is current.
    @param images the images of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawHud(OpenGL4DoomImageRenderer &images, int tic, int viewportWidth, int viewportHeight);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the line segments is current.
    */
    void dispose();
};

#endif
