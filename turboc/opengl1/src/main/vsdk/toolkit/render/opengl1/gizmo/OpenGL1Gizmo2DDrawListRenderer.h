#ifndef __OPN_GL_1_GZM_2D_DRWLST_RNDR__
#define __OPN_GL_1_GZM_2D_DRWLST_RNDR__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

class LabelImageProvider;

/**
Draws a `Gizmo2DDrawList` over a viewport with the OpenGL 1 fixed function
pipeline: the OpenGL backend of the 2D presentations of the gizmos (`InputGizmo2DPainter`,
the labels of `TranslateGizmo2DPainter` and `RotateGizmo2DPainter`...), as
the Xlib and AWT draw list renderers are the 2D ones.

Polygons (which must be convex) are drawn as triangle fans, lines with
`OpenGL1LineRenderer` and labels as textured quads with the images of a
`LabelImageCache`, all over the whole surface of the viewport set and
clipped to the area of the viewport with the scissor test. The state changed
is restored.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`Jogl4Gizmo2DDrawListRenderer`.

There must be one renderer for each list drawn in a frame, as the images of
the labels not drawn in a call are released at its end.
*/
class OpenGL1Gizmo2DDrawListRenderer {
private:
    LabelImageCache labels;

    static void drawPolygon(const Matrix4x4d& toClip,
                            const Gizmo2DDrawList::Primitive& p);
    static void drawLine(const Matrix4x4d& toClip,
                         const Gizmo2DDrawList::Primitive& p);
    void drawLabel(const Matrix4x4d& toClip,
                   const Gizmo2DDrawList::Primitive& p);
    static void unload(ArrayList<RGBAImageUncompressed*> images);

    OpenGL1Gizmo2DDrawListRenderer(const OpenGL1Gizmo2DDrawListRenderer& other);
    OpenGL1Gizmo2DDrawListRenderer& operator=(
        const OpenGL1Gizmo2DDrawListRenderer& other);

public:
    /**
    @param provider rasterizer of the texts of the labels (not owned)
    */
    explicit OpenGL1Gizmo2DDrawListRenderer(LabelImageProvider* provider);

    /**
    @return the measurer of the texts as this renderer draws them, for the
    painters that lay out labels
    */
    LabelImageCache* getLabelImageCache();

    /**
    @param list primitives, in pixels of the viewport from its upper left
    corner
    @param viewportStartX left pixel of the viewport in the surface
    @param viewportStartY lower pixel of the viewport in the surface
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param surfaceWidth width of the surface, in pixels (0 to take it from
    the current OpenGL viewport)
    @param surfaceHeight height of the surface, in pixels
    */
    void draw(const Gizmo2DDrawList& list, int viewportStartX,
              int viewportStartY, int viewportWidth, int viewportHeight,
              int surfaceWidth, int surfaceHeight);

    /**
    Deletes the textures of the labels.
    PRE: the OpenGL context that created them is current.
    */
    void disposeGlResources();

    /**
    Forgets the textures of the labels, because the context that owned them
    is gone; they are created again when needed.
    */
    void invalidateGlResources();
};

#endif
