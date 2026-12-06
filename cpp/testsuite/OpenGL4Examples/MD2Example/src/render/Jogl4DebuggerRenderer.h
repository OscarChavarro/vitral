#ifndef __MD2_EXAMPLE_JOGL4_DEBUGGER_RENDERER__
#define __MD2_EXAMPLE_JOGL4_DEBUGGER_RENDERER__

#include "render/Jogl4DebuggerHudRenderer.h"

class DebuggerModel;
class LabelImageProvider;

/**
Draws the scene of `Md2AssetViewer`: the MD2 mesh lit by the first light,
the element of the model the host selected, the lights as billboards, and
the HUD. While an element is selected, the mesh is drawn with an opacity of
`Jogl4Md2ViewerSelectionRenderer::SURFACE_OPACITY` over a first pass of the
selection, so the parts of the selection that the model hides show through.

C++ port of Java's `render.Jogl4DebuggerRenderer` (the Java name is kept, as
in the other OpenGL4 examples). C++ port note: the methods work on the
current OpenGL context (Java receives a `GLAutoDrawable`).
*/
class Jogl4DebuggerRenderer {
public:
    /// @param labels the rasterizer of the texts of the HUD (not owned)
    Jogl4DebuggerRenderer(DebuggerModel* model, LabelImageProvider* labels);

    void init();
    void display();
    void reshape(int width, int height);
    void dispose();

private:
    DebuggerModel* model;
    Jogl4DebuggerHudRenderer hudRenderer;
};

#endif
