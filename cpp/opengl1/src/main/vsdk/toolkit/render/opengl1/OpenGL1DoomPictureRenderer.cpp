#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1DoomPictureRenderer.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"

OpenGL1DoomPictureRenderer::OpenGL1DoomPictureRenderer()
    : palette(nullptr), pictures(), images()
{
}

OpenGL1DoomPictureRenderer::~OpenGL1DoomPictureRenderer()
{
    for ( int i = 0; i < images.size(); i++ ) {
        delete images.get(i);
    }
}

int OpenGL1DoomPictureRenderer::powerOfTwoFor(int size)
{
    int power = 1;
    while ( power < size ) {
        power *= 2;
    }
    return power;
}

RGBImageUncompressed* OpenGL1DoomPictureRenderer::enlargeToPowersOfTwo(
    const RGBImageUncompressed& image)
{
    const int width = powerOfTwoFor(image.getXSize());
    const int height = powerOfTwoFor(image.getYSize());
    const int top = height - image.getYSize();
    RGBImageUncompressed* enlarged = new RGBImageUncompressed();
    enlarged->init(width, height);
    for ( int y = 0; y < image.getYSize(); y++ ) {
        for ( int x = 0; x < image.getXSize(); x++ ) {
            RGBPixel pixel;
            image.getPixelRgb(x, y, &pixel);
            enlarged->putPixel(x, top + y, &pixel);
        }
    }
    return enlarged;
}

RGBImageUncompressed* OpenGL1DoomPictureRenderer::imageOf(
    const DoomPicture& picture, const RGBColorPalette& inPalette)
{
    if ( &inPalette != palette ) {
        releaseImages();
        palette = &inPalette;
    }
    if ( picture.isEmpty() ) {
        return nullptr;
    }
    for ( int i = 0; i < pictures.size(); i++ ) {
        if ( pictures.get(i) == &picture ) {
            return images.get(i);
        }
    }
    RGBImageUncompressed* exported = picture.exportToRgbImage(inPalette);
    RGBImageUncompressed* image = enlargeToPowersOfTwo(*exported);
    delete exported;
    pictures.add(&picture);
    images.add(image);
    return image;
}

void OpenGL1DoomPictureRenderer::draw(const DoomPicture& picture,
                                     const RGBColorPalette& inPalette,
                                     const int rectangle[4],
                                     int viewportWidth, int viewportHeight)
{
    RGBImageUncompressed* image = imageOf(picture, inPalette);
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
    // The part of the texture that has the picture
    const float u = static_cast<float>(picture.getWidth()) / image->getXSize();
    const float v =
        static_cast<float>(picture.getHeight()) / image->getYSize();
    const float uvs[12] = {
        0, 0,  u, 0,  u, v,
        0, 0,  u, v,  0, v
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

void OpenGL1DoomPictureRenderer::releaseImages()
{
    for ( int i = 0; i < images.size(); i++ ) {
        OpenGL1ImageRenderer::unload(images.get(i));
        delete images.get(i);
    }
    pictures.clear();
    images.clear();
    palette = nullptr;
}
