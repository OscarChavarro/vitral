#include <glad/gl.h>

#include "vsdk/toolkit/render/opengl4/OpenGL4DoomPictureRenderer.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"

OpenGL4DoomPictureRenderer::OpenGL4DoomPictureRenderer()
    : palette(nullptr), pictures(), images()
{
}

OpenGL4DoomPictureRenderer::~OpenGL4DoomPictureRenderer()
{
    for ( int i = 0; i < images.size(); i++ ) {
        delete images.get(i);
    }
}

RGBImageUncompressed* OpenGL4DoomPictureRenderer::imageOf(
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
    RGBImageUncompressed* image = picture.exportToRgbImage(inPalette);
    pictures.add(&picture);
    images.add(image);
    return image;
}

void OpenGL4DoomPictureRenderer::draw(const DoomPicture& picture,
                                     const RGBColorPalette& inPalette,
                                     const int rectangle[4],
                                     int viewportWidth, int viewportHeight)
{
    RGBImageUncompressed* image = imageOf(picture, inPalette);
    const int textureName = image == nullptr ?
        0 : OpenGL4ImageRenderer::activate(image);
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
    OpenGL4ImageRenderer::drawTexturedQuad(textureName, matrix, positions, 6,
        uvs, 6, 1.0f, 1.0f, 1.0f);
    delete[] matrix;
    OpenGL4ImageRenderer::deactivate(image);
    if ( cullFaceWasEnabled ) {
        glEnable(GL_CULL_FACE);
    }
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void OpenGL4DoomPictureRenderer::releaseImages()
{
    for ( int i = 0; i < images.size(); i++ ) {
        OpenGL4ImageRenderer::unload(images.get(i));
        delete images.get(i);
    }
    pictures.clear();
    images.clear();
    palette = nullptr;
}
