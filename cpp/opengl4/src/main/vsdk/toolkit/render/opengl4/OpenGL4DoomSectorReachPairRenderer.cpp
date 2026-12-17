#include <glad/gl.h>

#include "vsdk/toolkit/render/opengl4/OpenGL4DoomSectorReachPairRenderer.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"

OpenGL4DoomSectorReachPairRenderer::OpenGL4DoomSectorReachPairRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), labels()
{
}

void OpenGL4DoomSectorReachPairRenderer::draw(const DoomSectorReachPair& pair,
                                              int viewportWidth,
                                              int viewportHeight)
{
    labels.clear();
    DoomSectorReachPairPainter::paintHud(&labels, pair);
    labelRenderer.draw(labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL4DoomSectorReachPairRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
