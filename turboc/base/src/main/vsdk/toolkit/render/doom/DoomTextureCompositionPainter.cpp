#include "vsdk/toolkit/common/VSDK.h"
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

const double DoomTextureCompositionPainter::FRAME_WIDTH = 3.0;
const double DoomTextureCompositionPainter::SELECTED_FRAME_WIDTH = 6.0;

ColorRgb DoomTextureCompositionPainter::getPatchColor(long patch)
{
    return PastelColors::colorOf(0.0, patch);
}

// C++ port note: one String temporary per statement (gcc 2.7.2)
ArrayList<String> DoomTextureCompositionPainter::getLabels(const DoomTextureComposition& composition)
{
    const DoomTextureDefinition& definition = composition.getDefinition();
    const long count = composition.getPatchCount();
    ArrayList<String> labels;
    String size(String::valueOf(definition.getWidth()));
    String place(composition.getLump());

    labels.add(definition.getName());
    labels.add("Type: WALL TEXTURE");
    size += " x ";
    size += String::valueOf(definition.getHeight());
    size += " pixels, ";
    size += String::valueOf(count);
    size += count == 1 ? " patch" : " patches";
    labels.add(size);
    place += ", texture[";
    place += String::valueOf(composition.getIndex());
    place += "]";
    labels.add(place);
    return labels;
}

ArrayList<String> DoomTextureCompositionPainter::getPatchLabels(const DoomTextureComposition& composition, long patch)
{
    const DoomPicture& picture = composition.getPatchPicture(patch);
    ArrayList<String> labels;
    String name("patch[");
    String size("not in the WAD");

    name += String::valueOf(patch);
    name += "]: ";
    name += composition.getPlacement(patch).getPatchName();
    labels.add(name);
    labels.add(getPlaceLabel(composition, patch));
    if ( !picture.isEmpty() ) {
        size = String::valueOf(picture.getWidth());
        size += " x ";
        size += String::valueOf(picture.getHeight());
        size += " pixels";
    }
    labels.add(size);
    return labels;
}

String DoomTextureCompositionPainter::getPlaceLabel(const DoomTextureComposition& composition, long patch)
{
    const DoomPatchPlacement& placement = composition.getPlacement(patch);
    String label("PNAMES[");

    label += String::valueOf(placement.getPatchIndex());
    label += "] at (";
    label += String::valueOf(placement.getOriginX());
    label += ", ";
    label += String::valueOf(placement.getOriginY());
    label += ")";
    return label;
}

ArrayList<String> DoomTextureCompositionPainter::getTileLabels(const DoomTextureComposition& composition, long patch,
                                                               BOOLEAN detailed)
{
    ArrayList<String> labels;
    String name(String::valueOf(patch));

    if ( !detailed ) {
        labels.add(name);
        return labels;
    }
    name += ": ";
    name += composition.getPlacement(patch).getPatchName();
    labels.add(name);
    labels.add(getPlaceLabel(composition, patch));
    return labels;
}

String DoomTextureCompositionPainter::getScaleLabel(const DoomTextureCompositionLayout& layout)
{
    const double patchScale = layout.getPatchScale();
    String label("Scale ");

    label += String::valueOf(layout.getTextureScale());
    label += ":1";
    if ( patchScale == layout.getTextureScale() ) {
        return label;
    }
    label += ", patches ";
    if ( patchScale < 1.0 ) {
        label += "1:";
        label += String::valueOf((long)Math::round(1.0 / patchScale));
    }
    else {
        label += String::valueOf((long)patchScale);
        label += ":1";
    }
    return label;
}

void DoomTextureCompositionPainter::addLabel(Gizmo2DDrawList* out, const String& text, double left, double top,
                                             const ColorRgb& color, int fontSize, int lineHeight,
                                             const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const double width = measurer->getTextWidth(text, fontSize);

    out->addOverlayRectangle(left - 3.0, top + 1.0, width + 6.0, lineHeight - 2.0, ColorRgb(0.0, 0.0, 0.0));
    out->addOverlayLabel(left + width / 2.0, top + lineHeight / 2.0, text, color, fontSize,
        Gizmo2DDrawList::Alignment::CENTER);
}

double DoomTextureCompositionPainter::addColumn(Gizmo2DDrawList* out, const ArrayList<String>& labels, double top,
                                                const ColorRgb& color, int viewportWidth,
                                                const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    double lineTop = top;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        const double width = measurer->getTextWidth(labels.get(i), fontSize);
        addLabel(out, labels.get(i), viewportWidth - DoomTextureLumpPainter::MARGIN - width, lineTop, color, fontSize,
            lineHeight, measurer);
        lineTop += lineHeight;
    }
    return lineTop;
}

void DoomTextureCompositionPainter::addFrame(Gizmo2DDrawList* out, const long r[4], double distance,
                                             const ColorRgb& color, double width)
{
    const double left = r[0] - distance;
    const double top = r[1] - distance;
    const double right = r[2] + distance;
    const double bottom = r[3] + distance;
    const double corner = width / 2.0;

    out->addOverlayLine(left - corner, top, right + corner, top, color, width);
    out->addOverlayLine(right, top, right, bottom, color, width);
    out->addOverlayLine(right + corner, bottom, left - corner, bottom, color, width);
    out->addOverlayLine(left, bottom, left, top, color, width);
}

BOOLEAN DoomTextureCompositionPainter::overlaps(const ArrayList<long>& rectangles, const long r[4])
{
    long i;

    for ( i = 0; i + 3 < rectangles.size(); i += 4 ) {
        if ( r[0] < rectangles.get(i + 2) && rectangles.get(i) < r[2] && r[1] < rectangles.get(i + 3) &&
             rectangles.get(i + 1) < r[3] ) {
            return TRUE;
        }
    }
    return FALSE;
}

void DoomTextureCompositionPainter::addNumbers(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                                               const DoomTextureCompositionLayout& layout, long selectedPatch,
                                               const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const int fontSize = DoomTextureCompositionLayout::TILE_FONT_SIZE;
    const int lineHeight = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
    ArrayList<long> numbers;
    long p;
    int i;

    for ( p = 0; p < composition.getPatchCount(); p++ ) {
        long frame[4];
        long number[4];
        if ( !layout.getPatchFrame(p, frame) ) {
            continue;
        }
        const String text = String::valueOf(p);
        const long width = measurer->getTextWidth(text, fontSize) + 6;
        number[0] = frame[0] + 3;
        number[1] = frame[1] + 3;
        number[2] = number[0] + width;
        number[3] = number[1] + lineHeight;
        while ( number[2] <= frame[2] && overlaps(numbers, number) ) {
            number[0] += width;
            number[2] += width;
        }
        if ( number[2] <= frame[2] && number[3] <= frame[3] ) {
            ColorRgb color(1.0, 1.0, 1.0);
            for ( i = 0; i < 4; i++ ) {
                numbers.add(number[i]);
            }
            if ( p != selectedPatch ) {
                color = getPatchColor(p);
            }
            addLabel(out, text, number[0] + 3.0, (double)number[1], color, fontSize, lineHeight, measurer);
        }
    }
}

void DoomTextureCompositionPainter::paint(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                                          const DoomTextureCompositionLayout& layout, long selectedPatch,
                                          int viewportWidth, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    const int tileLine = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
    const BOOLEAN selected = selectedPatch >= 0 && selectedPatch < composition.getPatchCount();
    const double top =
        addColumn(out, getLabels(composition), DoomTextureLumpPainter::MARGIN, white, viewportWidth, measurer);
    const String scale = getScaleLabel(layout);
    long texture[4];
    long frame[4];
    long tile[4];
    long p;
    long i;

    if ( selected ) {
        addColumn(out, getPatchLabels(composition, selectedPatch), top + lineHeight / 2.0,
            getPatchColor(selectedPatch), viewportWidth, measurer);
    }

    layout.getTextureRectangle(texture);
    addFrame(out, texture, FRAME_WIDTH / 2.0, white, FRAME_WIDTH);
    addLabel(out, scale, (texture[0] + texture[2] - measurer->getTextWidth(scale, fontSize)) / 2.0,
        texture[3] + 4.0, white, fontSize, lineHeight, measurer);
    for ( p = 0; p < composition.getPatchCount(); p++ ) {
        const ColorRgb color = getPatchColor(p);
        const ArrayList<String> lines = getTileLabels(composition, p, layout.isDetailed());
        ColorRgb lineColor(1.0, 1.0, 1.0);
        if ( p != selectedPatch ) {
            lineColor = color;
        }
        if ( layout.getPatchFrame(p, frame) ) {
            addFrame(out, frame, -FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
        layout.getPatchRectangle(p, tile);
        for ( i = 0; i < lines.size(); i++ ) {
            addLabel(out, lines.get(i), (double)tile[0], tile[1] - 3.0 - (lines.size() - i) * tileLine, lineColor,
                DoomTextureCompositionLayout::TILE_FONT_SIZE, tileLine, measurer);
        }
        if ( tile[2] > tile[0] && p != selectedPatch ) {
            addFrame(out, tile, FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
    }
    if ( selected ) {
        if ( layout.getPatchFrame(selectedPatch, frame) ) {
            addFrame(out, frame, -SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
        layout.getPatchRectangle(selectedPatch, tile);
        if ( tile[2] > tile[0] ) {
            addFrame(out, tile, SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
    }
    addNumbers(out, composition, layout, selectedPatch, measurer);
}
