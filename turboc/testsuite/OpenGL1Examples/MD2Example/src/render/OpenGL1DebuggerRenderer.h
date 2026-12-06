#ifndef __OPENGL1_MD2_DEBUG_RENDERER__
#define __OPENGL1_MD2_DEBUG_RENDERER__

#include "render/OpenGL1DebuggerHudRenderer.h"

class DebuggerModel;
class LabelImageProvider;

/**
Draws the scene of `Md2AssetViewer`: the MD2 mesh lit by the first light,
the element of the model the host selected, the lights as billboards, and
the HUD. While an element is selected, the mesh is drawn with an opacity of
`OpenGL1Md2ViewerSelectionRenderer::SURFACE_OPACITY` over a first pass of the
selection, so the parts of the selection that the model hides show through.

OpenGL 1 counterpart of Java's `Jogl4DebuggerRenderer`.
*/
class OpenGL1DebuggerRenderer {
private:
    DebuggerModel *model;
    OpenGL1DebuggerHudRenderer hudRenderer;

    OpenGL1DebuggerRenderer(const OpenGL1DebuggerRenderer &other);
    OpenGL1DebuggerRenderer &operator=(const OpenGL1DebuggerRenderer &other);

public:
    /**
    @param model the state shown (not owned)
    @param provider the rasterizer of the texts of the HUD (not owned)
    */
    OpenGL1DebuggerRenderer(DebuggerModel *model, LabelImageProvider *provider);

    void display();
    void reshape(int width, int height);
    /** PRE: the OpenGL context is current */
    void dispose();
};

#endif
