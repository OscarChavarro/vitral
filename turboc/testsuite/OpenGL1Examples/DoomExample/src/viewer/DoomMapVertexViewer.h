#ifndef __DOOM_EXAMPLE_VERTEX_VIEWER__
#define __DOOM_EXAMPLE_VERTEX_VIEWER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapVertexRenderer.h"

class Camera;
class DoomMap;
class DoomMapScene;
class DoomMapVertexPicker;

/**
The vertices of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the columns of 3D vertices
of each vertex of the map (`DoomMapVertexColumn`), drawn with `OpenGL1DoomMapVertexRenderer`. It draws the vertices
that are selected (all of them, one of them or none), and puts a camera over them in a plan view
(`DoomViewerPlanView`) that frames the whole map or shows the selected vertex with what is around it. `pick` finds the
vertex under the pointer (`DoomMapVertexPicker`); one that only the 3D model has gets a note beside it.

C++ port of the `DoomMapVertexViewer` of the DoomExample of the cpp port, with the OpenGL 1 renderer and GLUT.
*/
class DoomMapVertexViewer
{
  public:
    /// The distance from a vertex alone to the side of the box that the view frames, in map units
    static const double CONTEXT_DISTANCE;

  private:
    enum { NONE = -2, ALL = -1 };

    GlutLabelImageProvider labelImageProvider;
    OpenGL1DoomMapVertexRenderer renderer;
    ArrayList<DoomMapVertexColumn> columns;
    ArrayList<DoomMapVertexColumn> shown;
    long selected;
    /// The finder of vertices, made the first time the user picks one of the map, or null
    DoomMapVertexPicker *picker;
    /// The vertex with a note, when hasNote
    DoomMapVertexPick noted;
    BOOLEAN hasNote;

    DoomMapVertexViewer(const DoomMapVertexViewer &other);
    DoomMapVertexViewer &operator=(const DoomMapVertexViewer &other);

  public:
    DoomMapVertexViewer();
    ~DoomMapVertexViewer();

    /**
    Takes the vertices of a map, none of them selected
    */
    void setMap(const DoomMap &map);

    void selectAllVertices();

    /**
    Selects only a vertex, by its index among the vertices of the map; an index out of them selects none
    */
    void selectVertex(long index);

    void unselectAllVertices();

    BOOLEAN hasSelection() const;

    /**
    Whether a vertex, or all of them with -1, is what is selected
    */
    BOOLEAN isSelected(long vertex) const;

    /**
    Finds the vertex under the pointer, and shows the note of one that only the 3D model has, instead of the note
    before it.
    @param scene gives the surfaces of the map, asked for once
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the vertex among the vertices of the map, or -1 when it is not one of them
    */
    long pick(Camera *camera, const DoomMapScene &scene, double x, double y);

    /**
    Puts a camera over the selected vertices, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the selected vertices. PRE: an OpenGL 1 context is current.
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, BOOLEAN overTheScene);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the vertices is current.
    */
    void dispose();
};

#endif
