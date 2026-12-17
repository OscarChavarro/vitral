#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1DoomSectorReachPairRenderer.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"

OpenGL1DoomSectorReachPairRenderer::OpenGL1DoomSectorReachPairRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), labels()
{
}

void OpenGL1DoomSectorReachPairRenderer::draw(const DoomSectorReachPair& pair,
                                              int viewportWidth,
                                              int viewportHeight)
{
    labels.clear();
    DoomSectorReachPairPainter::paintHud(&labels, pair);
    labelRenderer.draw(labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomSectorReachPairRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
