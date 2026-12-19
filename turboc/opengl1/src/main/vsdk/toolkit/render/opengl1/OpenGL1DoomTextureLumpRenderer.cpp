#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.h"

#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"

OpenGL1DoomTextureLumpRenderer::OpenGL1DoomTextureLumpRenderer(
    LabelImageProvider* provider)
    : frameRenderer(provider), list(), texture(NULL), palette(NULL),
      pictures(), images()
{
}

OpenGL1DoomTextureLumpRenderer::~OpenGL1DoomTextureLumpRenderer()
{
    long i;

    for ( i = 0; i < images.size(); i++ ) {
        delete images.get(i);
    }
}

void OpenGL1DoomTextureLumpRenderer::draw(const DoomTextureLump& inTexture,
                                          const RGBColorPalette& inPalette,
                                          long tic, int viewportWidth,
                                          int viewportHeight)
{
    const InputGizmo2DPainter::TextMeasurer* measurer =
        frameRenderer.getLabelImageCache();
    long rectangle[4];

    if ( &inTexture != texture || &inPalette != palette ) {
        releaseImages();
        texture = &inTexture;
        palette = &inPalette;
    }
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

int OpenGL1DoomTextureLumpRenderer::powerOfTwoFor(int size)
{
    int power = 1;

    while ( power < size ) {
        power *= 2;
    }
    return power;
}

RGBImageUncompressed* OpenGL1DoomTextureLumpRenderer::enlargeToPowersOfTwo(
    const RGBImageUncompressed& image)
{
    const int width = powerOfTwoFor(image.getXSize());
    const int height = powerOfTwoFor(image.getYSize());
    const int top = height - image.getYSize();
    RGBImageUncompressed* enlarged = new RGBImageUncompressed();
    RGBPixel pixel;
    int x;
    int y;

    enlarged->init(width, height);
    for ( y = 0; y < image.getYSize(); y++ ) {
        for ( x = 0; x < image.getXSize(); x++ ) {
            image.getPixelRgb(x, y, &pixel);
            enlarged->putPixel(x, top + y, &pixel);
        }
    }
    return enlarged;
}

RGBImageUncompressed* OpenGL1DoomTextureLumpRenderer::imageOf(
    const DoomPicture& picture)
{
    long i;
    RGBImageUncompressed* image;
    RGBImageUncompressed* exported;

    if ( picture.isEmpty() || palette == NULL ) {
        return NULL;
    }
    for ( i = 0; i < pictures.size(); i++ ) {
        if ( pictures.get(i) == &picture ) {
            return images.get(i);
        }
    }
    exported = picture.exportToRgbImage(*palette);
    image = enlargeToPowersOfTwo(*exported);
    delete exported;
    pictures.add(&picture);
    images.add(image);
    return image;
}

void OpenGL1DoomTextureLumpRenderer::drawPicture(const DoomPicture& picture,
                                                 const long rectangle[4],
                                                 int viewportWidth,
                                                 int viewportHeight)
{
    RGBImageUncompressed* image = imageOf(picture);
    const int textureId =
        image == NULL ? -1 : OpenGL1ImageRenderer::activate(image);
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullFaceWasEnabled = glIsEnabled(GL_CULL_FACE);
    // Pixels of the viewport (from its upper left corner) to clip space, by columns
    const float toClip[16] = {
        2.0f / viewportWidth, 0.0f, 0.0f, 0.0f,
        0.0f, -2.0f / viewportHeight, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 1.0f
    };
    const float x0 = (float)rectangle[0];
    const float y0 = (float)rectangle[1];
    const float x1 = (float)rectangle[2];
    const float y1 = (float)rectangle[3];
    const float positions[18] = {
        x0, y1, 0, x1, y1, 0, x1, y0, 0, x0, y1, 0, x1, y0, 0, x0, y0, 0
    };

    if ( textureId < 0 ) {
        return;
    }
    // The part of the texture that has the picture
    const float u = (float)picture.getWidth() / (float)image->getXSize();
    const float v = (float)picture.getHeight() / (float)image->getYSize();
    const float uvs[12] = {
        0, 0, u, 0, u, v, 0, 0, u, v, 0, v
    };

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    OpenGL1ImageRenderer::drawTexturedQuad(textureId, toClip, positions, 6,
        uvs, 6, 1.0f, 1.0f, 1.0f);
    OpenGL1ImageRenderer::deactivate(image);
    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
}

void OpenGL1DoomTextureLumpRenderer::releaseImages()
{
    long i;

    for ( i = 0; i < images.size(); i++ ) {
        OpenGL1ImageRenderer::unload(images.get(i));
        delete images.get(i);
    }
    pictures.clear();
    images.clear();
    texture = NULL;
    palette = NULL;
}

void OpenGL1DoomTextureLumpRenderer::disposeGlResources()
{
    releaseImages();
    frameRenderer.disposeGlResources();
}
