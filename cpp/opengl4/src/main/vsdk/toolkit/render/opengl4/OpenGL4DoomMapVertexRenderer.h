#ifndef __OPEN_GL_4_DOOM_MAP_VERTEX_RENDERER__
#define __OPEN_GL_4_DOOM_MAP_VERTEX_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo2DDrawListRenderer.h"

class Camera;
class LabelImageProvider;

/**
The OpenGL 4 member of the family of the `DoomMapVertexRenderer`s
(`Jogl4DoomMapVertexRenderer`, `Jogl2DoomMapVertexRenderer`,
`WebGLDoomMapVertexRenderer`, `OpenGL4DoomMapVertexRenderer`,
`OpenGL1DoomMapVertexRenderer`).

Draws vertices of a map of the Doom engine in the scene of the map: the white
boxes and the red points that `DoomMapVertexPainter` makes for each column,
with `OpenGL4LineRenderer`, and over the whole view their indexes, with
`OpenGL4Gizmo2DDrawListRenderer`, with the GL4 core pipeline. The boxes and
the points are drawn with the depth buffer as it is: whoever calls it clears
it first to draw them over what was drawn before.

C++ counterpart of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomMapVertexRenderer`.
*/
class OpenGL4DoomMapVertexRenderer {
private:
    OpenGL4Gizmo2DDrawListRenderer labelRenderer;
    Gizmo3DDrawList solids;
    Gizmo2DDrawList labels;

    OpenGL4DoomMapVertexRenderer(const OpenGL4DoomMapVertexRenderer& other);
    OpenGL4DoomMapVertexRenderer& operator=(
        const OpenGL4DoomMapVertexRenderer& other);

public:
    /**
    @param provider rasterizer of the indexes of the vertices (not owned)
    */
    explicit OpenGL4DoomMapVertexRenderer(LabelImageProvider* provider);

    /**
    Draws some columns over the whole viewport of a camera.
    PRE: an OpenGL 4 context is current.
    @param columns the vertices to draw
    @param emphasized whether they are drawn larger, as a vertex alone is
    @param notePosition where a vertex of the 3D model with a note is, or
    null for none
    @param note the text of the note
    */
    void draw(Camera* camera,
              const java::ArrayList<DoomMapVertexColumn>& columns,
              bool emphasized, const Vector3Dd* notePosition,
              const java::String& note);

    /**
    Deletes the textures of the indexes.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();
};

#endif
