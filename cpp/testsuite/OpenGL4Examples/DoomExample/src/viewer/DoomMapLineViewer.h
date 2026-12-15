#ifndef __DOOM_EXAMPLE_DOOM_MAP_LINE_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_LINE_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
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
is around it. `pick` finds the line under the pointer (`DoomMapLinePicker`); one that only the 3D model has gets a note
beside it.
*/
class DoomMapLineViewer
{
  public:
    /// The distance from a line alone to the side of the box that the view frames, in map units
    static constexpr double CONTEXT_DISTANCE = 512.0;

  private:
    static constexpr int NONE = -2;
    static constexpr int ALL = -1;

    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomMapLineRenderer renderer;
    java::ArrayList<DoomMapLineFrame> frames;
    java::ArrayList<DoomMapVertexColumn> columns;
    int selected;
    /// The finder of lines, made the first time the user picks one of the map, or null
    DoomMapLinePicker *picker;
    /// The line with a note, when hasNote
    DoomMapLinePick noted;
    bool hasNote;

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

    void unselectAllLines();

    bool hasSelection() const;

    /**
    Whether a line, or all of them with -1, is what is selected
    */
    bool isSelected(int line) const;

    /**
    Finds the line under the pointer, and shows the note of one that only the 3D model has, instead of the note before
    it.
    @param scene gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line among the lines of the map, or -1 when it is not one of them
    */
    int pick(Camera *camera, const DoomMapScene &scene, double x, double y);

    /**
    Puts a camera over the selected lines, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the selected lines. PRE: an OpenGL 4 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, bool overTheScene);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the lines is current.
    */
    void dispose();
};

#endif
