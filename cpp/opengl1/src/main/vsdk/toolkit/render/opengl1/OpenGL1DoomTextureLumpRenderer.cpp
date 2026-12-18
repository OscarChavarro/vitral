#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.h"

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"

OpenGL1DoomTextureLumpRenderer::OpenGL1DoomTextureLumpRenderer(
    LabelImageProvider* provider)
    : frameRenderer(provider), list(), texture(nullptr), palette(nullptr),
      pictures(), images()
{
}

OpenGL1DoomTextureLumpRenderer::~OpenGL1DoomTextureLumpRenderer()
{
    for ( int i = 0; i < images.size(); i++ ) {
        delete images.get(i);
    }
}

void OpenGL1DoomTextureLumpRenderer::draw(const DoomTextureLump& inTexture,
                                          const RGBColorPalette& inPalette,
                                          long long tic, int viewportWidth,
                                          int viewportHeight)
{
    if ( &inTexture != texture || &inPalette != palette ) {
        releaseImages();
        texture = &inTexture;
        palette = &inPalette;
    }
    const InputGizmo2DPainter::TextMeasurer* measurer =
        frameRenderer.getLabelImageCache();
    int rectangle[4];
    DoomTextureLumpPainter::calculateRectangle(inTexture,
        DoomTextureLumpPainter::MINI, tic, viewportWidth, viewportHeight,
        measurer, rectangle);
    drawPicture(inTexture.getPicture(), rectangle, viewportWidth,
        viewportHeight);
    DoomTextureLumpPainter::calculateRectangle(inTexture,
        DoomTextureLumpPainter::BIG, tic, viewportWidth, viewportHeight,
        measurer, rectangle);
    drawPicture(inTexture.getPicture(), rectangle, viewportWidth,
        viewportHeight);
    if ( inTexture.isAnimated() ) {
        DoomTextureLumpPainter::calculateRectangle(inTexture,
            DoomTextureLumpPainter::ANIMATION, tic, viewportWidth,
            viewportHeight, measurer, rectangle);
        drawPicture(inTexture.getFrame(inTexture.getFrameAt(tic)), rectangle,
            viewportWidth, viewportHeight);
    }
    list.clear();
    DoomTextureLumpPainter::paint(&list, inTexture, tic, viewportWidth,
        viewportHeight, measurer);
    frameRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

RGBImageUncompressed* OpenGL1DoomTextureLumpRenderer::imageOf(
    const DoomPicture& picture)
{
    if ( picture.isEmpty() || palette == nullptr ) {
        return nullptr;
    }
    for ( int i = 0; i < pictures.size(); i++ ) {
        if ( pictures.get(i) == &picture ) {
            return images.get(i);
        }
    }
    RGBImageUncompressed* image = picture.exportToRgbImage(*palette);
    pictures.add(&picture);
    images.add(image);
    return image;
}

void OpenGL1DoomTextureLumpRenderer::drawPicture(const DoomPicture& picture,
                                                 const int rectangle[4],
                                                 int viewportWidth,
                                                 int viewportHeight)
{
    RGBImageUncompressed* image = imageOf(picture);
    const int textureName = image == nullptr ?
        0 : OpenGL1ImageRenderer::activate(image);
    if ( textureName <= 0 ) {
        return;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullFaceWasEnabled = glIsEnabled(GL_CULL_FACE);
    glViewport(0, 0, viewportWidth, viewportHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    // Pixels of the viewport (from its upper left corner) to clip space
    const Matrix4x4d toClip = Matrix4x4d::identityMatrix()
        .withVal(0, 0, 2.0 / viewportWidth)
        .withVal(0, 3, -1.0)
        .withVal(1, 1, -2.0 / viewportHeight)
        .withVal(1, 3, 1.0);
    float* matrix = toClip.exportToFloatArrayColumnOrder();
    const float x0 = static_cast<float>(rectangle[0]);
    const float y0 = static_cast<float>(rectangle[1]);
    const float x1 = static_cast<float>(rectangle[2]);
    const float y1 = static_cast<float>(rectangle[3]);
    const float positions[18] = {
        x0, y1, 0,  x1, y1, 0,  x1, y0, 0,
        x0, y1, 0,  x1, y0, 0,  x0, y0, 0
    };
    const float uvs[12] = {
        0, 0,  1, 0,  1, 1,
        0, 0,  1, 1,  0, 1
    };
    OpenGL1ImageRenderer::drawTexturedQuad(textureName, matrix, positions, 6,
        uvs, 6, 1.0f, 1.0f, 1.0f);
    delete[] matrix;
    OpenGL1ImageRenderer::deactivate(image);
    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void OpenGL1DoomTextureLumpRenderer::releaseImages()
{
    for ( int i = 0; i < images.size(); i++ ) {
        OpenGL1ImageRenderer::unload(images.get(i));
        delete images.get(i);
    }
    pictures.clear();
    images.clear();
    texture = nullptr;
    palette = nullptr;
}

void OpenGL1DoomTextureLumpRenderer::disposeGlResources()
{
    releaseImages();
    frameRenderer.disposeGlResources();
}
