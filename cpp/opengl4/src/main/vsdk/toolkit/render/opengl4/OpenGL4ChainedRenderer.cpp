#include "vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.h"

OpenGL4ChainedRenderer::OpenGL4ChainedRenderer(OpenGL4ChainedRenderer *inNext)
    : next(inNext)
{
}

OpenGL4ChainedRenderer::~OpenGL4ChainedRenderer()
{
}

void OpenGL4ChainedRenderer::draw(Camera *camera, const RendererConfiguration *quality)
{
    drawElements(camera, quality);
    if (next != nullptr)
    {
        next->draw(camera, quality);
    }
}

void OpenGL4ChainedRenderer::release()
{
    releaseElements();
    if (next != nullptr)
    {
        next->release();
    }
}
