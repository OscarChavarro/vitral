#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/gizmo/InputGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

// Sizes, in pixels, designed for legacy resolutions
enum {
    INPUT_BASE_FONT_SIZE = 14,
    INPUT_BASE_MARGIN = 10,
    INPUT_BASE_GAP = 4,
    INPUT_BASE_PADDING_X = 3,
    INPUT_BASE_PADDING_Y = 1,
    INPUT_BASE_FRAME_THICKNESS = 1,
    INPUT_BASE_UNDERLINE_DISTANCE = 2,
    INPUT_BASE_UNDERLINE_THICKNESS = 2
};

static int maximum(int a, int b)
{
    return a > b ? a : b;
}

InputGizmo2DPainter::InputGizmo2DPainter()
{
}

void InputGizmo2DPainter::paint(Gizmo2DDrawList* outRef, const InputGizmo* gizmoRef,
    int viewportWidth, int viewportHeight,
    const ViewportElementScaler* scalerRef, const TextMeasurer& measurer)
{
    if ( outRef == NULL || gizmoRef == NULL || gizmoRef->getNumberOfFields() <= 0 ) {
        return;
    }
    int count = gizmoRef->getNumberOfFields();
    int fontSize = scalerRef->scaleSize(INPUT_BASE_FONT_SIZE);
    int margin = scalerRef->scaleSize(INPUT_BASE_MARGIN);
    int gap = scalerRef->scaleSize(INPUT_BASE_GAP);
    int paddingX = scalerRef->scaleSize(INPUT_BASE_PADDING_X);
    int paddingY = scalerRef->scaleSize(INPUT_BASE_PADDING_Y);
    int frameThickness =
        maximum(1, scalerRef->scaleSize(INPUT_BASE_FRAME_THICKNESS));
    int underlineDistance = scalerRef->scaleSize(INPUT_BASE_UNDERLINE_DISTANCE);
    int underlineThickness =
        maximum(1, scalerRef->scaleSize(INPUT_BASE_UNDERLINE_THICKNESS));
    int referenceWidth =
        measurer.getTextWidth(gizmoRef->getReferenceText(), fontSize);
    int textHeight = measurer.getTextHeight(fontSize);

    //---------------------------------------------------------------------
    ArrayList<ColorRgb> colors;
    ArrayList<String> texts;
    ArrayList<int> textWidths;
    ArrayList<int> frameWidths;
    int totalWidth = (count - 1) * gap;
    int i;

    for ( i = 0; i < count; i++ ) {
        colors.add(gizmoRef->getFieldDisplayColor(i));
        // An empty text (i.e. all its characters deleted) is a blank box
        String text = gizmoRef->getDisplayText(i);
        if ( text.isEmpty() ) {
            text = String(" ");
        }
        texts.add(text);
        textWidths.add(measurer.getTextWidth(texts.get(i), fontSize));
        frameWidths.add(maximum(referenceWidth, textWidths.get(i)) +
            2*(paddingX + frameThickness));
        totalWidth += frameWidths.get(i);
    }

    int frameHeight = textHeight + 2*(paddingY + frameThickness);
    int x = viewportWidth - margin - totalWidth;
    int top = viewportHeight - margin - frameHeight;

    for ( i = 0; i < count; i++ ) {
        addFrame(outRef, x, top, frameWidths.get(i), frameHeight, frameThickness,
                 colors.get(i));
        if ( i == gizmoRef->getSelectedField() ) {
            outRef->addOverlayRectangle(x, top + frameHeight + underlineDistance,
                frameWidths.get(i), underlineThickness, colors.get(i));
        }
        outRef->addOverlayLabel(x + (frameWidths.get(i) - textWidths.get(i)) / 2,
            top + frameHeight - frameThickness - paddingY, texts.get(i),
            colors.get(i), fontSize, Gizmo2DDrawList::Alignment::LOWER_LEFT);
        x += frameWidths.get(i) + gap;
    }
}

void InputGizmo2DPainter::addFrame(Gizmo2DDrawList* outRef, int x, int y,
    int width, int height, int thickness, const ColorRgb& c)
{
    outRef->addOverlayRectangle(x, y, width, thickness, c);
    outRef->addOverlayRectangle(x, y + height - thickness, width, thickness, c);
    outRef->addOverlayRectangle(x, y + thickness, thickness,
        height - 2*thickness, c);
    outRef->addOverlayRectangle(x + width - thickness, y + thickness, thickness,
        height - 2*thickness, c);
}
