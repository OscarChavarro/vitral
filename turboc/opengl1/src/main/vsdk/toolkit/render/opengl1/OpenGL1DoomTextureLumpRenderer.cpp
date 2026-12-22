#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.h"

#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

OpenGL1DoomTextureLumpRenderer::OpenGL1DoomTextureLumpRenderer(
    LabelImageProvider* provider)
    : frameRenderer(provider), pictureRenderer(), list(), texture(NULL)
{
}

void OpenGL1DoomTextureLumpRenderer::draw(const DoomTextureLump& inTexture,
                                          const RGBColorPalette& inPalette,
                                          long tic, int viewportWidth,
                                          int viewportHeight)
{
    const InputGizmo2DPainter::TextMeasurer* measurer =
        frameRenderer.getLabelImageCache();
    long rectangle[4];

    if ( &inTexture != texture ) {
        pictureRenderer.releaseImages();
        texture = &inTexture;
    }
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

void OpenGL1DoomTextureLumpRenderer::disposeGlResources()
{
    pictureRenderer.releaseImages();
    texture = NULL;
    frameRenderer.disposeGlResources();
}
