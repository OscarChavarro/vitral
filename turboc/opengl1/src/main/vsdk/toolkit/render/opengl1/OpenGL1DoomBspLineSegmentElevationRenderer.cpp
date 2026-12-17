#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomBspLineSegmentElevationRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"

OpenGL1DoomBspLineSegmentElevationRenderer::
    OpenGL1DoomBspLineSegmentElevationRenderer(LabelImageProvider* provider)
    : sideRenderer(provider), spanRenderer(provider), list()
{
}

void OpenGL1DoomBspLineSegmentElevationRenderer::draw(
    const DoomBspLineSegmentElevation& elevation,
    OpenGL1DoomImageRenderer& images, long tic, int viewportWidth,
    int viewportHeight)
{
    sideRenderer.draw(elevation.getSide(), images, tic, viewportWidth,
        viewportHeight);
    list.clear();
    DoomBspLineSegmentElevationPainter::paintSpan(&list, elevation,
        viewportWidth, viewportHeight, spanRenderer.getLabelImageCache());
    spanRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomBspLineSegmentElevationRenderer::disposeGlResources()
{
    sideRenderer.disposeGlResources();
    spanRenderer.disposeGlResources();
}
