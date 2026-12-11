#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBColorPaletteRenderer.h"

#include "vsdk/toolkit/render/RGBColorPalettePainter.h"

OpenGL1RGBColorPaletteRenderer::OpenGL1RGBColorPaletteRenderer(
    LabelImageProvider* provider)
    : listRenderer(provider), list()
{
}

void OpenGL1RGBColorPaletteRenderer::draw(const RGBColorPalette* palette,
                                          const String& name,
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

void OpenGL1RGBColorPaletteRenderer::disposeGlResources()
{
    listRenderer.disposeGlResources();
}
