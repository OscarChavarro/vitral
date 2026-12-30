#ifndef __OPN_GL_1_DOOM_LINE_RNDR__
#define __OPN_GL_1_DOOM_LINE_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class Camera;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomMapLineRenderer`s
(`Jogl4DoomMapLineRenderer`, `Jogl2DoomMapLineRenderer`,
`WebGLDoomMapLineRenderer`, `OpenGL4DoomMapLineRenderer`,
`OpenGL1DoomMapLineRenderer`).

Draws lines of a map of the Doom engine in the scene of the map: the yellow
quadrilaterals that `DoomMapLinePainter` makes for each frame and over them
the vertices as red points (`DoomMapVertexPainter`), with
`OpenGL1Gizmo3DDrawListRenderer`, and over the whole view the numbers of the
vertices, with `OpenGL1Gizmo2DDrawListRenderer`, with the fixed function
pipeline. The oriented edges of the lines (`DoomMapLineSideFrame`) are drawn
the same way, with their marks. The lines and the points are drawn with the depth buffer as it is:
whoever calls it clears it first to draw them over what was drawn before.

C++ port note: counterpart, for the fixed function pipeline, of the
`WebGLDoomMapLineRenderer` of the TypeScript port.
*/
class OpenGL1DoomMapLineRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL1DoomMapLineRenderer(const OpenGL1DoomMapLineRenderer& other);
    OpenGL1DoomMapLineRenderer& operator=(
        const OpenGL1DoomMapLineRenderer& other);

    void paintColumns(const ArrayList<DoomMapVertexColumn>& columns,
                      Camera* camera);
    void paintEnds(const DoomMapLineFrame& frame, Camera* camera);
    void drawLists(Camera* camera, const Vector3Dd* notePosition,
                   const String& note);

public:
    /**
    @param provider rasterizer of the numbers of the vertices (not owned)
    */
    explicit OpenGL1DoomMapLineRenderer(LabelImageProvider* provider);

    /**
    Draws all the lines of a map, with all its vertices, over the whole
    viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param frames the lines to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null
    for none
    @param note the text of the note
    */
    void drawAll(Camera* camera, const ArrayList<DoomMapLineFrame>& frames,
                 const ArrayList<DoomMapVertexColumn>& columns,
                 const Vector3Dd* notePosition, const String& note);

    /**
    Draws a line alone, larger, with its two vertices, over the whole viewport
    of a camera.
    PRE: an OpenGL 1 context is current.
    @param notePosition where a line of the 3D model with a note is, or null
    for none
    @param note the text of the note
    */
    void drawOne(Camera* camera, const DoomMapLineFrame& frame,
                 const Vector3Dd* notePosition, const String& note);

    /**
    Draws all the oriented edges of a map, with all its vertices, over the
    whole viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param sides the edges to draw
    @param columns the vertices to draw, with their numbers
    @param notePosition where a line of the 3D model with a note is, or null
    for none
    @param note the text of the note
    */
    void drawAllSides(Camera* camera,
                      const ArrayList<DoomMapLineSideFrame>& sides,
                      const ArrayList<DoomMapVertexColumn>& columns,
                      const Vector3Dd* notePosition, const String& note);

    /**
    Draws the oriented edges of a side, thick and with their vertices, among
    the other edges of its sector, thin, over the whole viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param sides the edges of the side: one, unless several lines share it
    @param sectorSides the other edges of the sector of the side
    @param notePosition where a line of the 3D model with a note is, or null
    for none
    @param note the text of the note
    */
    void drawSide(Camera* camera,
                  const ArrayList<DoomMapLineSideFrame>& sides,
                  const ArrayList<DoomMapLineSideFrame>& sectorSides,
                  const Vector3Dd* notePosition, const String& note);

    /**
    Deletes the textures of the numbers.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
