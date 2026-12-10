#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.h"

OpenGL1ChainedRenderer::OpenGL1ChainedRenderer(OpenGL1ChainedRenderer *inNext)
    : next(inNext)
{
}

OpenGL1ChainedRenderer::~OpenGL1ChainedRenderer()
{
}

void OpenGL1ChainedRenderer::draw(Camera *camera, const RendererConfiguration *quality)
{
    drawElements(camera, quality);
    if (next != NULL)
    {
        next->draw(camera, quality);
    }
}

void OpenGL1ChainedRenderer::release()
{
    releaseElements();
    if (next != NULL)
    {
        next->release();
    }
}
