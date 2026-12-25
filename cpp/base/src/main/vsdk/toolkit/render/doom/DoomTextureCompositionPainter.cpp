#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double DoomTextureCompositionPainter::FRAME_WIDTH;
constexpr double DoomTextureCompositionPainter::SELECTED_FRAME_WIDTH;

ColorRgb DoomTextureCompositionPainter::getPatchColor(int patch)
{
    return PastelColors::colorOf(0.0, patch);
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getLabels(const DoomTextureComposition& composition)
{
    const DoomTextureDefinition& definition = composition.getDefinition();
    const int count = composition.getPatchCount();
    java::ArrayList<java::String> labels;
    labels.add(definition.getName());
    labels.add("Type: WALL TEXTURE");
    labels.add(java::String::valueOf(definition.getWidth()) + " x " + java::String::valueOf(definition.getHeight()) +
               " pixels, " + java::String::valueOf(count) + (count == 1 ? " patch" : " patches"));
    labels.add(composition.getLump() + ", texture[" + java::String::valueOf(composition.getIndex()) + "]");
    return labels;
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getPatchLabels(const DoomTextureComposition& composition,
                                                                            int patch)
{
    const DoomPicture& picture = composition.getPatchPicture(patch);
    java::ArrayList<java::String> labels;
    labels.add(java::String("patch[") + java::String::valueOf(patch) + "]: " +
               composition.getPlacement(patch).getPatchName());
    labels.add(getPlaceLabel(composition, patch));
    labels.add(picture.isEmpty() ? java::String("not in the WAD") :
        java::String::valueOf(picture.getWidth()) + " x " + java::String::valueOf(picture.getHeight()) + " pixels");
    return labels;
}

java::String DoomTextureCompositionPainter::getPlaceLabel(const DoomTextureComposition& composition, int patch)
{
    const DoomPatchPlacement& placement = composition.getPlacement(patch);
    return java::String("PNAMES[") + java::String::valueOf(placement.getPatchIndex()) + "] at (" +
        java::String::valueOf(placement.getOriginX()) + ", " + java::String::valueOf(placement.getOriginY()) + ")";
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getTileLabels(const DoomTextureComposition& composition,
                                                                           int patch, bool detailed)
{
    java::ArrayList<java::String> labels;
    if ( !detailed ) {
        labels.add(java::String::valueOf(patch));
        return labels;
    }
    labels.add(java::String::valueOf(patch) + ": " + composition.getPlacement(patch).getPatchName());
    labels.add(getPlaceLabel(composition, patch));
    return labels;
}

java::String DoomTextureCompositionPainter::getScaleLabel(const DoomTextureCompositionLayout& layout)
{
    const double patchScale = layout.getPatchScale();
    const java::String label = java::String("Scale ") + java::String::valueOf(layout.getTextureScale()) + ":1";
    if ( patchScale == layout.getTextureScale() ) {
        return label;
    }
    return label + ", patches " + (patchScale < 1.0 ?
        java::String("1:") + java::String::valueOf(static_cast<int>(java::Math::round(1.0 / patchScale))) :
        java::String::valueOf(static_cast<int>(patchScale)) + ":1");
}

void DoomTextureCompositionPainter::addLabel(Gizmo2DDrawList* outRef, const java::String& text, double left, double top,
                                             const ColorRgb& color, int fontSize, int lineHeight,
                                             const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const double width = measurerRef->getTextWidth(text, fontSize);
    outRef->addOverlayRectangle(left - 3.0, top + 1.0, width + 6.0, lineHeight - 2.0, ColorRgb(0.0, 0.0, 0.0));
    outRef->addOverlayLabel(left + width / 2.0, top + lineHeight / 2.0, text, color, fontSize,
        Gizmo2DDrawList::Alignment::CENTER);
}

double DoomTextureCompositionPainter::addColumn(Gizmo2DDrawList* outRef, const java::ArrayList<java::String>& labels,
                                                double top, const ColorRgb& color, int viewportWidth,
                                                const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    double lineTop = top;
    for ( int i = 0; i < labels.size(); i++ ) {
        const double width = measurerRef->getTextWidth(labels.get(i), fontSize);
        addLabel(outRef, labels.get(i), viewportWidth - DoomTextureLumpPainter::MARGIN - width, lineTop, color, fontSize,
            lineHeight, measurerRef);
        lineTop += lineHeight;
    }
    return lineTop;
}

void DoomTextureCompositionPainter::addFrame(Gizmo2DDrawList* outRef, const int rRef[4], double distance,
                                             const ColorRgb& color, double width)
{
    const double left = rRef[0] - distance;
    const double top = rRef[1] - distance;
    const double right = rRef[2] + distance;
    const double bottom = rRef[3] + distance;
    const double corner = width / 2.0;
    outRef->addOverlayLine(left - corner, top, right + corner, top, color, width);
    outRef->addOverlayLine(right, top, right, bottom, color, width);
    outRef->addOverlayLine(right + corner, bottom, left - corner, bottom, color, width);
    outRef->addOverlayLine(left, bottom, left, top, color, width);
}

bool DoomTextureCompositionPainter::overlaps(const java::ArrayList<int>& rectangles, const int rRef[4])
{
    for ( int i = 0; i + 3 < rectangles.size(); i += 4 ) {
        if ( rRef[0] < rectangles.get(i + 2) && rectangles.get(i) < rRef[2] && rRef[1] < rectangles.get(i + 3) &&
             rectangles.get(i + 1) < rRef[3] ) {
            return true;
        }
    }
    return false;
}

void DoomTextureCompositionPainter::addNumbers(Gizmo2DDrawList* outRef, const DoomTextureComposition& composition,
                                               const DoomTextureCompositionLayout& layout, int selectedPatch,
                                               const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const int fontSize = DoomTextureCompositionLayout::TILE_FONT_SIZE;
    const int lineHeight = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
    java::ArrayList<int> numbers;
    for ( int p = 0; p < composition.getPatchCount(); p++ ) {
        int frame[4];
        if ( !layout.getPatchFrame(p, frame) ) {
            continue;
        }
        const java::String text = java::String::valueOf(p);
        const int width = measurerRef->getTextWidth(text, fontSize) + 6;
        int number[4] = { frame[0] + 3, frame[1] + 3, frame[0] + 3 + width, frame[1] + 3 + lineHeight };
        while ( number[2] <= frame[2] && overlaps(numbers, number) ) {
            number[0] += width;
            number[2] += width;
        }
        if ( number[2] <= frame[2] && number[3] <= frame[3] ) {
            for ( int i = 0; i < 4; i++ ) {
                numbers.add(number[i]);
            }
            addLabel(outRef, text, number[0] + 3.0, number[1],
                p == selectedPatch ? ColorRgb(1.0, 1.0, 1.0) : getPatchColor(p), fontSize, lineHeight, measurerRef);
        }
    }
}

void DoomTextureCompositionPainter::paint(Gizmo2DDrawList* outRef, const DoomTextureComposition& composition,
                                          const DoomTextureCompositionLayout& layout, int selectedPatch,
                                          int viewportWidth, const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    const bool selected = selectedPatch >= 0 && selectedPatch < composition.getPatchCount();
    const double top =
        addColumn(outRef, getLabels(composition), DoomTextureLumpPainter::MARGIN, white, viewportWidth, measurerRef);
    if ( selected ) {
        addColumn(outRef, getPatchLabels(composition, selectedPatch), top + lineHeight / 2.0,
            getPatchColor(selectedPatch), viewportWidth, measurerRef);
    }

    int texture[4];
    layout.getTextureRectangle(texture);
    const java::String scale = getScaleLabel(layout);
    addFrame(outRef, texture, FRAME_WIDTH / 2.0, white, FRAME_WIDTH);
    addLabel(outRef, scale, (texture[0] + texture[2] - measurerRef->getTextWidth(scale, fontSize)) / 2.0,
        texture[3] + 4.0, white, fontSize, lineHeight, measurerRef);
    for ( int p = 0; p < composition.getPatchCount(); p++ ) {
        const ColorRgb color = getPatchColor(p);
        int frame[4];
        if ( layout.getPatchFrame(p, frame) ) {
            addFrame(outRef, frame, -FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
        int tile[4];
        layout.getPatchRectangle(p, tile);
        const java::ArrayList<java::String> lines = getTileLabels(composition, p, layout.isDetailed());
        const int tileLine = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
        for ( int i = 0; i < lines.size(); i++ ) {
            addLabel(outRef, lines.get(i), tile[0], tile[1] - 3.0 - (lines.size() - i) * tileLine,
                p == selectedPatch ? white : color, DoomTextureCompositionLayout::TILE_FONT_SIZE, tileLine, measurerRef);
        }
        if ( tile[2] > tile[0] && p != selectedPatch ) {
            addFrame(outRef, tile, FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
    }
    if ( selected ) {
        int frame[4];
        if ( layout.getPatchFrame(selectedPatch, frame) ) {
            addFrame(outRef, frame, -SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
        int tile[4];
        layout.getPatchRectangle(selectedPatch, tile);
        if ( tile[2] > tile[0] ) {
            addFrame(outRef, tile, SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
    }
    addNumbers(outRef, composition, layout, selectedPatch, measurerRef);
}
