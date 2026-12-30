#ifndef __OPN_GL_1_GZM_3D_DRWLST_RNDR__
#define __OPN_GL_1_GZM_3D_DRWLST_RNDR__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

class Camera;
class InfinitePlaneGizmo;
class ReferenceFrameGizmo;
class RotateGizmo;
class ScaleGizmo;
class TranslateGizmo;

/**
Draws the world space primitives of the gizmos (see `Gizmo3DDrawList`, built
by the 3D painters of `vsdk/toolkit/render/gizmo`) in OpenGL immediate mode,
the same primitives the GL4 adapter draws: the opaque ones first and then
the translucent ones, blended and without depth writes. Lines use the wide
lines of OpenGL, and their depth bias is a translation in clip space.

Usage (render thread, once per frame, after the transformation matrix of the
gizmo has been set):
<pre>
    OpenGL1Gizmo3DDrawListRenderer::drawTranslateGizmo(gizmo, camera);
</pre>

C++ counterpart of Java's `Jogl2Gizmo3DDrawListRenderer`.
*/
class OpenGL1Gizmo3DDrawListRenderer {
private:
    OpenGL1Gizmo3DDrawListRenderer();

    static unsigned int primitiveType(Gizmo3DDrawList::Kind kind);
    static void drawWithDepthTest(const Gizmo3DDrawList& list,
                                  const Camera* camera);

public:
    /**
    Draws the primitives of a list over the current contents of the surface,
    with the current state of the depth test. The matrices and the state
    changed are restored.
    @param list primitives to draw
    @param modelViewProjection matrix that takes them to clip space
    */
    static void draw(const Gizmo3DDrawList& list,
                     const Matrix4x4d& modelViewProjection);

    /**
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    static void drawTranslateGizmo(TranslateGizmo* gizmo, const Camera* camera);

    /**
    @param gizmo gizmo to draw; its transformation matrix must be set
    @param camera camera that views the gizmo
    */
    static void drawRotateGizmo(const RotateGizmo* gizmo, const Camera* camera);

    /**
    @param gizmo gizmo to draw; its transformation matrix and scale must be
    set
    @param camera camera that views the gizmo
    */
    static void drawScaleGizmo(ScaleGizmo* gizmo, const Camera* camera);

    /**
    @param gizmo gizmo to draw
    @param camera camera that views the gizmo
    */
    static void drawInfinitePlaneGizmo(const InfinitePlaneGizmo* gizmo,
                                       Camera* camera);

    /**
    Draws the axes of a reference frame gizmo in a square area of the
    surface, with its lower left corner at the given position, without the
    depth test (its labels are drawn as a `Gizmo2DDrawList`, see
    `ReferenceFrameGizmo2DPainter::paintLabels`). The OpenGL viewport is
    restored.

    C++ port note: Java draws the reference frame only in its GL4 viewport
    window (`Jogl4Gizmo3DDrawListRenderer.drawReferenceFrameGizmo`); this
    port also has an OpenGL 1 viewport window.
    @param gizmo gizmo to draw
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera::getRotation()`
    @param pixelStartX horizontal position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    @param pixelStartY vertical position, in pixels of the surface, of the
    lower left corner of the area of the gizmo
    */
    static void drawReferenceFrameGizmo(const ReferenceFrameGizmo* gizmo,
                                        const Matrix4x4d& cameraRotation,
                                        int pixelStartX, int pixelStartY);
};

#endif
