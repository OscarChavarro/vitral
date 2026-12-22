#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureCompositionRenderer.h"

#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"

OpenGL1DoomTextureCompositionRenderer::OpenGL1DoomTextureCompositionRenderer(
    LabelImageProvider* provider)
    : frameRenderer(provider), pictureRenderer(), list(),
      composition(NULL), layout(NULL), layoutWidth(0), layoutHeight(0)
{
}

OpenGL1DoomTextureCompositionRenderer::~OpenGL1DoomTextureCompositionRenderer()
{
    delete layout;
}

void OpenGL1DoomTextureCompositionRenderer::draw(
    const DoomTextureComposition& inComposition,
    const RGBColorPalette& palette, long selectedPatch, int viewportWidth,
    int viewportHeight)
{
    const InputGizmo2DPainter::TextMeasurer* measurer =
        frameRenderer.getLabelImageCache();
    long rectangle[4];
    long p;

    if ( &inComposition != composition ) {
        pictureRenderer.releaseImages();
    }
    if ( layout == NULL || &inComposition != composition ||
         viewportWidth != layoutWidth || viewportHeight != layoutHeight ) {
        delete layout;
        layout = new DoomTextureCompositionLayout(inComposition,
            viewportWidth, viewportHeight, measurer);
        composition = &inComposition;
        layoutWidth = viewportWidth;
        layoutHeight = viewportHeight;
    }
    layout->getTextureRectangle(rectangle);
    pictureRenderer.draw(composition->getTexture(), palette, rectangle,
        viewportWidth, viewportHeight);
    for ( p = 0; p < composition->getPatchCount(); p++ ) {
        layout->getPatchRectangle(p, rectangle);
        pictureRenderer.draw(composition->getPatchPicture(p), palette,
            rectangle, viewportWidth, viewportHeight);
    }
    list.clear();
    DoomTextureCompositionPainter::paint(&list, *composition, *layout,
        selectedPatch, viewportWidth, measurer);
    frameRenderer.draw(list, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomTextureCompositionRenderer::disposeGlResources()
{
    pictureRenderer.releaseImages();
    frameRenderer.disposeGlResources();
    delete layout;
    layout = NULL;
    composition = NULL;
}
