#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/font/VgaFont.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1VgaTextScreenDumpRenderer.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

namespace {
// The rows of the image go up in its texture: its first row is the lower one
const float QUAD_UVS[12] = {
    0, 0,  1, 0,  1, 1,
    0, 0,  1, 1,  0, 1
};
}

OpenGL1VgaTextScreenDumpRenderer::OpenGL1VgaTextScreenDumpRenderer()
    : dump(nullptr), font(nullptr), image(nullptr)
{
}

OpenGL1VgaTextScreenDumpRenderer::~OpenGL1VgaTextScreenDumpRenderer()
{
    delete image;
}

void OpenGL1VgaTextScreenDumpRenderer::draw(const VgaTextScreenDump* inDump,
                                          const VgaFont* inFont,
                                          int viewportStartX,
                                          int viewportStartY,
                                          int viewportWidth,
                                          int viewportHeight)
{
    if ( inDump == nullptr || inFont == nullptr ) {
        return;
    }
    if ( inDump != dump || inFont != font || image == nullptr ) {
        disposeGlResources();
        dump = inDump;
        font = inFont;
        image = dump->computeImage(*font, true);
    }
    const int width = image->getXSize();
    const int height = image->getYSize();
    const int scale = VgaTextScreenDump::getScale(width, height, viewportWidth, viewportHeight);
    const int x0 = viewportStartX + VgaTextScreenDump::getOffset(width, scale, viewportWidth);
    const int y0 = viewportStartY + VgaTextScreenDump::getOffset(height, scale, viewportHeight);
    const int x1 = x0 + width * scale;
    const int y1 = y0 + height * scale;

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const int surfaceWidth = viewport[0] + viewport[2];
    const int surfaceHeight = viewport[1] + viewport[3];
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullFaceWasEnabled = glIsEnabled(GL_CULL_FACE);
    glViewport(0, 0, surfaceWidth, surfaceHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    // Pixels of the surface (from its lower left corner) to clip space
    const Matrix4x4d toClip = Matrix4x4d::identityMatrix()
        .withVal(0, 0, 2.0 / surfaceWidth)
        .withVal(0, 3, -1.0)
        .withVal(1, 1, 2.0 / surfaceHeight)
        .withVal(1, 3, -1.0);
    const float positions[18] = {
        (float)x0, (float)y0, 0,  (float)x1, (float)y0, 0,  (float)x1, (float)y1, 0,
        (float)x0, (float)y0, 0,  (float)x1, (float)y1, 0,  (float)x0, (float)y1, 0
    };
    const OpenGL1ImageRenderer::TextureFilterMode previousMode =
        OpenGL1ImageRenderer::getTextureFilterMode();
    OpenGL1ImageRenderer::setTextureFilterMode(OpenGL1ImageRenderer::TextureFilterMode::NEAREST);
    const int texture = OpenGL1ImageRenderer::activate(image);
    OpenGL1ImageRenderer::setTextureFilterMode(previousMode);
    float* matrix = toClip.exportToFloatArrayColumnOrder();
    OpenGL1ImageRenderer::drawTexturedQuad(texture, matrix, positions, 6, QUAD_UVS, 6,
        1.0f, 1.0f, 1.0f);
    delete[] matrix;

    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void OpenGL1VgaTextScreenDumpRenderer::disposeGlResources()
{
    if ( image != nullptr ) {
        OpenGL1ImageRenderer::unload(image);
        delete image;
    }
    dump = nullptr;
    font = nullptr;
    image = nullptr;
}
