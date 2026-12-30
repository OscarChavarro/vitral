#ifndef __OPN_GL_1_DOOM_VERTEX_RNDR__
#define __OPN_GL_1_DOOM_VERTEX_RNDR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

class Camera;
class LabelImageProvider;

/**
The OpenGL 1 member of the family of the `DoomMapVertexRenderer`s
(`Jogl4DoomMapVertexRenderer`, `Jogl2DoomMapVertexRenderer`,
`WebGLDoomMapVertexRenderer`, `OpenGL4DoomMapVertexRenderer`,
`OpenGL1DoomMapVertexRenderer`).

Draws vertices of a map of the Doom engine in the scene of the map: the white
boxes and the red points that `DoomMapVertexPainter` makes for each column,
with `OpenGL1LineRenderer`, and over the whole view their indexes, with
`OpenGL1Gizmo2DDrawListRenderer`, with the fixed function pipeline. The boxes and
the points are drawn with the depth buffer as it is: whoever calls it clears
it first to draw them over what was drawn before.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomMapVertexRenderer`.
*/
class OpenGL1DoomMapVertexRenderer {
private:
    OpenGL1Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL1DoomMapVertexRenderer(const OpenGL1DoomMapVertexRenderer& other);
    OpenGL1DoomMapVertexRenderer& operator=(
        const OpenGL1DoomMapVertexRenderer& other);

public:
    /**
    @param provider rasterizer of the indexes of the vertices (not owned)
    */
    explicit OpenGL1DoomMapVertexRenderer(LabelImageProvider* provider);

    /**
    Draws some columns over the whole viewport of a camera.
    PRE: an OpenGL 1 context is current.
    @param columns the vertices to draw
    @param emphasized whether they are drawn larger, as a vertex alone is
    @param notePosition where a vertex of the 3D model with a note is, or
    null for none
    @param note the text of the note
    */
    void draw(Camera* camera,
              const ArrayList<DoomMapVertexColumn>& columns,
              BOOLEAN emphasized, const Vector3Dd* notePosition,
              const String& note);

    /**
    Deletes the textures of the indexes.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
