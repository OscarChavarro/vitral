#ifndef __OPENGL1_MD2_HUD_RENDERER__
#define __OPENGL1_MD2_HUD_RENDERER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

class DebuggerModel;
class LabelImageProvider;
class Md2ViewerSelectionGeometry;
class OpenGL1Gizmo2DDrawListRenderer;

/**
The HUD of `Md2AssetViewer`: a black strip across the top of the viewport
with the selected animation on the left and the object the XYZ keys move on
the right and, when an element of the model is selected, a strip across the
bottom that describes it and a label at each of its vertices (red for the
emphasized one).

OpenGL 1 counterpart of Java's `Jogl4DebuggerHudRenderer`. C++ port note:
the texts are labels of a `Gizmo2DDrawList`, drawn by an
`OpenGL1Gizmo2DDrawListRenderer` with the images of a `LabelImageProvider`
(Java paints them with `java.awt.Graphics2D`); the label cache of that
renderer paints a text again only when it changes.
*/
class OpenGL1DebuggerHudRenderer {
private:
    DebuggerModel *model;
    OpenGL1Gizmo2DDrawListRenderer *overlay;
    Gizmo2DDrawList list;
    int viewportWidth;
    int viewportHeight;

    String animationMessage() const;
    String selectedObjectMessage() const;
    void addStrip(int top, int width, int height, const String &left, const String &right);
    void addLabel(int width, int height, const Vector3Dd &position, const String &text,
                  BOOLEAN emphasized);

    OpenGL1DebuggerHudRenderer(const OpenGL1DebuggerHudRenderer &other);
    OpenGL1DebuggerHudRenderer &operator=(const OpenGL1DebuggerHudRenderer &other);

public:
    /**
    @param model the state shown (not owned)
    @param provider the rasterizer of the texts (not owned)
    */
    OpenGL1DebuggerHudRenderer(DebuggerModel *model, LabelImageProvider *provider);
    ~OpenGL1DebuggerHudRenderer();

    void updateViewportSize(int width, int height);

    /**
    @param selection what the selected element looks like, or NULL
    */
    void draw(const Md2ViewerSelectionGeometry *selection);

    /** PRE: the OpenGL context is current */
    void dispose();
};

#endif
