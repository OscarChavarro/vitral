#include "vsdk/toolkit/render/opengl4/OpenGL4DoomTextureLumpRenderer.h"

#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

OpenGL4DoomTextureLumpRenderer::OpenGL4DoomTextureLumpRenderer(
    LabelImageProvider* provider)
    : frameRenderer(provider), list(), pictureRenderer(),
      texture(nullptr)
{
}

void OpenGL4DoomTextureLumpRenderer::draw(const DoomTextureLump& inTexture,
                                          const RGBColorPalette& inPalette,
                                          long long tic, int viewportWidth,
                                          int viewportHeight)
{
    if ( &inTexture != texture ) {
        pictureRenderer.releaseImages();
        texture = &inTexture;
    }
    const InputGizmo2DPainter::TextMeasurer* measurer =
        frameRenderer.getLabelImageCache();
    int rectangle[4];
    DoomTextureLumpPainter::calculateRectangle(inTexture,
        DoomTextureLumpPainter::MINI, tic, viewportWidth, viewportHeight,
        measurer, rectangle);
    pictureRenderer.draw(inTexture.getPicture(), inPalette, rectangle,
        viewportWidth, viewportHeight);
    DoomTextureLumpPainter::calculateRectangle(inTexture,
        DoomTextureLumpPainter::BIG, tic, viewportWidth, viewportHeight,
        measurer, rectangle);
    pictureRenderer.draw(inTexture.getPicture(), inPalette, rectangle,
        viewportWidth, viewportHeight);
    if ( inTexture.isAnimated() ) {
        DoomTextureLumpPainter::calculateRectangle(inTexture,
            DoomTextureLumpPainter::ANIMATION, tic, viewportWidth,
            viewportHeight, measurer, rectangle);
        pictureRenderer.draw(inTexture.getFrame(inTexture.getFrameAt(tic)),
            inPalette, rectangle, viewportWidth, viewportHeight);
    }
    list.clear();
    DoomTextureLumpPainter::paint(&list, inTexture, tic, viewportWidth,
        viewportHeight, measurer);
    frameRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL4DoomTextureLumpRenderer::disposeGlResources()
{
    pictureRenderer.releaseImages();
    texture = nullptr;
    frameRenderer.disposeGlResources();
}
