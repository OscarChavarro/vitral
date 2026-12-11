#include "vsdk/toolkit/render/opengl4/OpenGL4RGBColorPaletteRenderer.h"

#include "vsdk/toolkit/render/RGBColorPalettePainter.h"

OpenGL4RGBColorPaletteRenderer::OpenGL4RGBColorPaletteRenderer(
    LabelImageProvider* provider)
    : listRenderer(provider), list()
{
}

void OpenGL4RGBColorPaletteRenderer::draw(const RGBColorPalette* palette,
                                          const java::String& name,
                                          int selectedColor,
                                          int viewportStartX,
                                          int viewportStartY,
                                          int viewportWidth,
                                          int viewportHeight)
{
    list.clear();
    RGBColorPalettePainter::paint(&list, palette, name, selectedColor,
        viewportWidth, viewportHeight, *listRenderer.getLabelImageCache());
    listRenderer.draw(list, viewportStartX, viewportStartY, viewportWidth,
        viewportHeight, 0, 0);
}

void OpenGL4RGBColorPaletteRenderer::disposeGlResources()
{
    listRenderer.disposeGlResources();
}
