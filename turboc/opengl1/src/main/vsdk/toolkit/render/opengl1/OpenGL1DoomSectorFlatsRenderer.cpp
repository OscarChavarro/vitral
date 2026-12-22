#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomSectorFlatsRenderer.h"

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
      skyPicture(NULL), skyImage(NULL)
{
}

OpenGL1DoomSectorFlatsRenderer::~OpenGL1DoomSectorFlatsRenderer()
{
    delete skyImage;
}

void OpenGL1DoomSectorFlatsRenderer::draw(
    const DoomSector& sector, const DoomSkyBackground& sky,
    const DoomMapMedia& media, OpenGL1DoomImageRenderer& images, long tic,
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
    const DoomPicture& picture = media.getSky();

    if ( &picture == skyPicture ) {
        return;
    }
    releaseSky();
    skyPicture = &picture;
    if ( !picture.isEmpty() ) {
        skyImage = picture.exportToRgbImage(media.getPalette());
    }
}

void OpenGL1DoomSectorFlatsRenderer::releaseSky()
{
    if ( skyImage != NULL ) {
        OpenGL1ImageRenderer::unload(skyImage);
        delete skyImage;
    }
    skyPicture = NULL;
    skyImage = NULL;
}

void OpenGL1DoomSectorFlatsRenderer::drawFlats(
    const DoomSector& sector, const DoomSkyBackground& sky,
    OpenGL1DoomImageRenderer& images, long tic, int viewportWidth,
    int viewportHeight)
{
    int flat;
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullFaceWasEnabled = glIsEnabled(GL_CULL_FACE);
    // Pixels of the viewport (from its upper left corner) to clip space, by columns
    const float toClip[16] = {
        2.0f / viewportWidth, 0.0f, 0.0f, 0.0f,
        0.0f, -2.0f / viewportHeight, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 1.0f
    };

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    for ( flat = DoomSectorFlatsPainter::CEILING;
          flat <= DoomSectorFlatsPainter::FLOOR; flat++ ) {
        RGBImageUncompressed* image = skyImage;
        if ( !DoomSectorFlatsPainter::isSky(sector, flat, sky) ) {
            image = images.activate(images.frameAt(images.indexOf(
                DoomSectorFlatsPainter::getFlatName(sector, flat), TRUE),
                tic));
        }
        const int texture =
            image == NULL ? -1 : OpenGL1ImageRenderer::activate(image);
        if ( texture < 0 ) {
            continue;
        }
        double r[4];
        double t[4];
        DoomSectorFlatsPainter::calculateRectangle(flat, viewportWidth,
            viewportHeight, r);
        DoomSectorFlatsPainter::calculateTextureCoordinates(
            image->getXSize(), image->getYSize(), t);
        const float positions[18] = {
            (float)r[0], (float)r[3], 0, (float)r[2], (float)r[3], 0,
            (float)r[2], (float)r[1], 0, (float)r[0], (float)r[3], 0,
            (float)r[2], (float)r[1], 0, (float)r[0], (float)r[1], 0
        };
        const float uvs[12] = {
            (float)t[0], (float)t[3], (float)t[2], (float)t[3],
            (float)t[2], (float)t[1], (float)t[0], (float)t[3],
            (float)t[2], (float)t[1], (float)t[0], (float)t[1]
        };
        // The renderers of the map share the texture, and keep their own filter
        GLint filter;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        OpenGL1ImageRenderer::drawTexturedQuad(texture, toClip, positions, 6,
            uvs, 6, 1.0f, 1.0f, 1.0f);
        OpenGL1ImageRenderer::activate(image);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        OpenGL1ImageRenderer::deactivate(image);
    }
    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
}

void OpenGL1DoomSectorFlatsRenderer::disposeGlResources()
{
    releaseSky();
    backgroundRenderer.disposeGlResources();
    frameRenderer.disposeGlResources();
}
