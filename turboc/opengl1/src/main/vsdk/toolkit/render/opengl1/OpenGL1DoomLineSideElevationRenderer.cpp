#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomLineSideElevationRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"

OpenGL1DoomLineSideElevationRenderer::OpenGL1DoomLineSideElevationRenderer(
    LabelImageProvider* provider)
    : backgroundRenderer(provider), frameRenderer(provider), list()
{
}

void OpenGL1DoomLineSideElevationRenderer::draw(
    const DoomLineSideElevation& elevation, OpenGL1DoomImageRenderer& images,
    long tic, int viewportWidth, int viewportHeight)
{
    list.clear();
    DoomLineSideElevationPainter::paintBackground(&list, elevation,
        viewportWidth, viewportHeight);
    backgroundRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
    drawParts(elevation, images, tic, viewportWidth, viewportHeight);
    list.clear();
    DoomLineSideElevationPainter::paintFrame(&list, elevation, viewportWidth,
        viewportHeight, frameRenderer.getLabelImageCache());
    frameRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomLineSideElevationRenderer::drawParts(
    const DoomLineSideElevation& elevation, OpenGL1DoomImageRenderer& images,
    long tic, int viewportWidth, int viewportHeight)
{
    long i;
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
    for ( i = 0; i < elevation.getParts().size(); i++ ) {
        const DoomLineSideElevationPart& part = elevation.getParts().get(i);
        RGBImageUncompressed* image = images.activate(
            images.frameAt(images.indexOf(part.getImage(), FALSE), tic));
        const int texture =
            image == NULL ? -1 : OpenGL1ImageRenderer::activate(image);
        if ( texture < 0 ) {
            continue;
        }
        double r[4];
        double t[4];
        DoomLineSideElevationPainter::calculateRectangle(elevation, part,
            viewportWidth, viewportHeight, r);
        DoomLineSideElevationPainter::calculateTextureCoordinates(part,
            image->getXSize(), image->getYSize(), tic, t);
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

void OpenGL1DoomLineSideElevationRenderer::disposeGlResources()
{
    backgroundRenderer.disposeGlResources();
    frameRenderer.disposeGlResources();
}
