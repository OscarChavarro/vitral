#include "vsdk/toolkit/render/opengl4/OpenGL4DoomColorMapRenderer.h"

#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"

OpenGL4DoomColorMapRenderer::OpenGL4DoomColorMapRenderer(
    LabelImageProvider* provider)
    : listRenderer(provider), list()
{
}

void OpenGL4DoomColorMapRenderer::draw(const RGBColorPalette* original,
                                        const DoomColorMap& map,
                                        int viewportStartX,
                                        int viewportStartY,
                                        int viewportWidth,
                                        int viewportHeight)
{
    list.clear();
    DoomColorMapPainter::paint(&list, original, map, viewportWidth,
        viewportHeight);
    listRenderer.draw(list, viewportStartX, viewportStartY, viewportWidth,
        viewportHeight, 0, 0);
}

void OpenGL4DoomColorMapRenderer::disposeGlResources()
{
    listRenderer.disposeGlResources();
}
