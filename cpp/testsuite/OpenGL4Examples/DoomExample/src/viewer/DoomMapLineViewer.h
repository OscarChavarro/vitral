#ifndef __DOOM_EXAMPLE_DOOM_MAP_LINE_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_LINE_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomMapLineRenderer.h"

class Camera;
class DoomMap;
class DoomMapLinePicker;
class DoomMapScene;

/**
The lines of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the upright frame of each line
of the map (`DoomMapLineFrame`), drawn in yellow with `OpenGL4DoomMapLineRenderer`. It draws the lines that are selected
(all of them, with the numbers of all the vertices; one of them, with the numbers of its two vertices; or none), and
puts a camera over them in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected line with what
is around it. `pickLine` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a
note beside it.

It also draws the oriented edges of the lines, which are their sides (`DoomMapLineSideFrame`): all of them, or one among
the other edges of its sector, which the plan view frames. Then `pickLineSide` finds the side of the line where the
pointer is. Either lines or sides are selected, never both.
*/
class DoomMapLineViewer
{
  public:
    /// The distance from a line alone to the side of the box that the view frames, in map units
    static constexpr double CONTEXT_DISTANCE = 512.0;
    /// The distance from a sector to the side of the box that the view frames, in map units
    static constexpr double SECTOR_MARGIN = 256.0;

  private:
    static constexpr int NONE = -2;
    static constexpr int ALL = -1;

    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomMapLineRenderer renderer;
    java::ArrayList<DoomMapLineFrame> frames;
    java::ArrayList<DoomMapVertexColumn> columns;
    java::ArrayList<DoomLine> lines;
    java::ArrayList<DoomMapLineSideFrame> sides;
    /// The edges of the selected side, and the other ones of its sector
    java::ArrayList<DoomMapLineSideFrame> selectedSides;
    java::ArrayList<DoomMapLineSideFrame> sectorSides;
    int selected;
    /// Whether what is selected are sides of the lines, instead of lines
    bool withSides;
    /// The finder of lines, made the first time the user picks one of the map, or null
    DoomMapLinePicker *picker;
    /// The line with a note, when hasNote
    DoomMapLinePick noted;
    bool hasNote;

    /**
    Finds the line of the map near the pointer
    @return whether there is one
    */
    bool pick(Camera *camera, const DoomMapScene &scene, double x, double y, DoomMapLinePick *outPick);

    DoomMapLineViewer(const DoomMapLineViewer &other);
    DoomMapLineViewer &operator=(const DoomMapLineViewer &other);

  public:
    DoomMapLineViewer();
    ~DoomMapLineViewer();

    /**
    Takes the lines of a map, none of them selected
    */
    void setMap(const DoomMap &map);

    void selectAllLines();

    /**
    Selects only a line, by its index among the lines of the map; an index out of them selects none
    */
    void selectLine(int index);

    void selectAllLineSides();

    /**
    Selects only a side, by its index among the sides of the map; a side that no line has selects none
    */
    void selectLineSide(int index);

    /**
    Removes the selection, of lines or of sides
    */
    void unselectAll();

    bool hasSelection() const;
    bool hasLineSelection() const;
    bool hasLineSideSelection() const;

    /**
    Whether a line, or all of them with -1, is what is selected
    */
    bool isLineSelected(int line) const;

    /**
    Whether a side, or all of them with -1, is what is selected
    */
    bool isLineSideSelected(int lineSide) const;

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param scene gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    int pickLine(Camera *camera, const DoomMapScene &scene, double x, double y);

    /**
    Finds the side of the nearest line where the pointer is, or its only side, with the same notes as pickLine. When
    that side is the selected one it gives the other side of the line, so that picking the same place again goes from
    one to the other: both edges are over each other where the line is.
    @return the index of the side among the sides of the map, or -1 when there is none
    */
    int pickLineSide(Camera *camera, const DoomMapScene &scene, double x, double y);

    /**
    Puts a camera over the selected lines or sides, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the selected lines or sides. PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, bool overTheScene);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the lines is current.
    */
    void dispose();
};

#endif
