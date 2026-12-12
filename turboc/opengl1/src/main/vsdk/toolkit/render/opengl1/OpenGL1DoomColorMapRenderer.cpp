#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomColorMapRenderer.h"

#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"

OpenGL1DoomColorMapRenderer::OpenGL1DoomColorMapRenderer(
    LabelImageProvider* provider)
    : listRenderer(provider), list()
{
}

void OpenGL1DoomColorMapRenderer::draw(const RGBColorPalette* original,
                                       const DoomColorMap* map,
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

void OpenGL1DoomColorMapRenderer::disposeGlResources()
{
    listRenderer.disposeGlResources();
}
