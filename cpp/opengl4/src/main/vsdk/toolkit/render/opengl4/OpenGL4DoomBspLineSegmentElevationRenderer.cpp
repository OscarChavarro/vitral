#include <glad/gl.h>

#include "vsdk/toolkit/render/opengl4/OpenGL4DoomBspLineSegmentElevationRenderer.h"

#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"

OpenGL4DoomBspLineSegmentElevationRenderer::OpenGL4DoomBspLineSegmentElevationRenderer(
    LabelImageProvider* provider)
    : sideRenderer(provider), spanRenderer(provider), list()
{
}

void OpenGL4DoomBspLineSegmentElevationRenderer::draw(
    const DoomBspLineSegmentElevation& elevation,
    OpenGL4DoomImageRenderer& images, int tic, int viewportWidth,
    int viewportHeight)
{
    sideRenderer.draw(elevation.getSide(), images, tic, viewportWidth,
        viewportHeight);
    list.clear();
    DoomBspLineSegmentElevationPainter::paintSpan(&list, elevation,
        viewportWidth, viewportHeight, spanRenderer.getLabelImageCache());
    spanRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL4DoomBspLineSegmentElevationRenderer::disposeGlResources()
{
    sideRenderer.disposeGlResources();
    spanRenderer.disposeGlResources();
}
