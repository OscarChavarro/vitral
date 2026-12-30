#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1DoomSectorFlatsRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSector.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomSectorFlatsPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"

OpenGL1DoomSectorFlatsRenderer::OpenGL1DoomSectorFlatsRenderer(
    LabelImageProvider* provider)
    : backgroundRenderer(provider), frameRenderer(provider), list(),
      skyPicture(nullptr), skyImage(nullptr)
{
}

OpenGL1DoomSectorFlatsRenderer::~OpenGL1DoomSectorFlatsRenderer()
{
    delete skyImage;
}

void OpenGL1DoomSectorFlatsRenderer::draw(
    const DoomSector& sector, const DoomSkyBackground& sky,
    const DoomMapMedia& media, OpenGL1DoomImageRenderer& images, int tic,
    int viewportWidth, int viewportHeight)
{
    updateSky(media);
    list.clear();
    DoomSectorFlatsPainter::paintBackground(&list, viewportWidth,
        viewportHeight);
    backgroundRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    drawFlats(sector, sky, images, tic, viewportWidth, viewportHeight);
    list.clear();
    DoomSectorFlatsPainter::paintFrame(&list, sector, sky, viewportWidth,
        viewportHeight, frameRenderer.getLabelImageCache());
    frameRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomSectorFlatsRenderer::updateSky(const DoomMapMedia& media)
{
    const DoomPicture* picture = &media.getSky();
    if ( picture == skyPicture ) {
        return;
    }
    releaseSky();
    skyPicture = picture;
    skyImage = picture->isEmpty() ?
        nullptr : picture->exportToRgbImage(media.getPalette());
}

void OpenGL1DoomSectorFlatsRenderer::releaseSky()
{
    if ( skyImage != nullptr ) {
        OpenGL1ImageRenderer::unload(skyImage);
        delete skyImage;
    }
    skyPicture = nullptr;
    skyImage = nullptr;
}

void OpenGL1DoomSectorFlatsRenderer::drawFlats(
    const DoomSector& sector, const DoomSkyBackground& sky,
    OpenGL1DoomImageRenderer& images, int tic, int viewportWidth,
    int viewportHeight)
{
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
    for ( int flat = DoomSectorFlatsPainter::CEILING;
          flat <= DoomSectorFlatsPainter::FLOOR; flat++ ) {
        RGBImageUncompressed* image =
            DoomSectorFlatsPainter::isSky(sector, flat, sky) ? skyImage :
            images.activate(images.frameAt(images.indexOf(
                DoomSectorFlatsPainter::getFlatName(sector, flat), true), tic));
        const int texture = image == nullptr ?
            0 : OpenGL1ImageRenderer::activate(image);
        if ( texture <= 0 ) {
            continue;
        }
        double r[4];
        double t[4];
        DoomSectorFlatsPainter::calculateRectangle(flat, viewportWidth,
            viewportHeight, r);
        DoomSectorFlatsPainter::calculateTextureCoordinates(image->getXSize(),
            image->getYSize(), t);
        const float x0 = static_cast<float>(r[0]);
        const float y0 = static_cast<float>(r[1]);
        const float x1 = static_cast<float>(r[2]);
        const float y1 = static_cast<float>(r[3]);
        const float u0 = static_cast<float>(t[0]);
        const float v0 = static_cast<float>(t[1]);
        const float u1 = static_cast<float>(t[2]);
        const float v1 = static_cast<float>(t[3]);
        const float positions[18] = {
            x0, y1, 0,  x1, y1, 0,  x1, y0, 0,
            x0, y1, 0,  x1, y0, 0,  x0, y0, 0
        };
        const float uvs[12] = {
            u0, v1,  u1, v1,  u1, v0,
            u0, v1,  u1, v0,  u0, v0
        };
        // The renderers of the map share the texture, and keep their own filter
        GLint filter = GL_LINEAR;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        OpenGL1ImageRenderer::drawTexturedQuad(texture, matrix, positions, 6,
            uvs, 6, 1.0f, 1.0f, 1.0f);
        OpenGL1ImageRenderer::activate(image);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        OpenGL1ImageRenderer::deactivate(image);
    }
    delete[] matrix;
    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void OpenGL1DoomSectorFlatsRenderer::disposeGlResources()
{
    releaseSky();
    backgroundRenderer.disposeGlResources();
    frameRenderer.disposeGlResources();
}
