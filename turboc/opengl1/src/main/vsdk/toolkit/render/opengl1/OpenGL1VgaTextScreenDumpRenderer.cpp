#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1VgaTextScreenDumpRenderer.h"

#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/font/VgaFont.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

OpenGL1VgaTextScreenDumpRenderer::OpenGL1VgaTextScreenDumpRenderer()
    : dump(NULL), font(NULL), image(NULL)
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
    GLint viewport[4];
    GLint unpackAlignment;
    char* pixels;

    if ( inDump == NULL || inFont == NULL ) {
        return;
    }
    if ( inDump != dump || inFont != font ) {
        disposeGlResources();
        dump = inDump;
        font = inFont;
        image = dump->computeImage(*font, TRUE);
    }
    if ( image == NULL ) {
        return;
    }
    pixels = image->getRawImageDirectBuffer();
    if ( pixels == NULL ) {
        return;
    }
    const int width = image->getXSize();
    const int height = image->getYSize();
    const int scale = VgaTextScreenDump::getScale(width, height,
        viewportWidth, viewportHeight);
    const int x0 = viewportStartX +
        VgaTextScreenDump::getOffset(width, scale, viewportWidth);
    const int y0 = viewportStartY +
        VgaTextScreenDump::getOffset(height, scale, viewportHeight);

    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpackAlignment);
    const int surfaceWidth = viewport[0] + viewport[2];
    const int surfaceHeight = viewport[1] + viewport[3];
    glPushAttrib(GL_ENABLE_BIT | GL_PIXEL_MODE_BIT | GL_CURRENT_BIT |
                 GL_TRANSFORM_BIT | GL_VIEWPORT_BIT);
    glViewport(0, 0, surfaceWidth, surfaceHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDisable(GL_FOG);

    // Pixels of the surface, from its lower left corner
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (GLdouble)surfaceWidth, 0.0, (GLdouble)surfaceHeight,
            -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    // A raster position out of the surface is invalid: an empty bitmap moves
    // it there from a valid one. The raw image stores its bottom row first,
    // as glDrawPixels expects
    glRasterPos2i(0, 0);
    glBitmap(0, 0, 0.0f, 0.0f, (GLfloat)x0, (GLfloat)y0, NULL);
    glPixelZoom((GLfloat)scale, (GLfloat)scale);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glDrawPixels(width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPixelStorei(GL_UNPACK_ALIGNMENT, unpackAlignment);
    glPopAttrib();
}

void OpenGL1VgaTextScreenDumpRenderer::disposeGlResources()
{
    delete image;
    dump = NULL;
    font = NULL;
    image = NULL;
}
