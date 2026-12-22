#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomColorMapPainter::ARROW_LENGTH = 28.0;
const double DoomColorMapPainter::ARROW_HEAD_LENGTH = 10.0;
const double DoomColorMapPainter::ARROW_HEAD_HALF_HEIGHT = 7.0;
const double DoomColorMapPainter::ARROW_SHAFT_HALF_HEIGHT = 3.0;
const double DoomColorMapPainter::ARROW_LINE_WIDTH = 2.0;

void DoomColorMapPainter::paint(Gizmo2DDrawList* out,
                                const RGBColorPalette* original,
                                const DoomColorMap* map, int viewportWidth,
                                int viewportHeight)
{
    double barHeight;
    int barWidth;
    double top;
    int rightLeft;
    int leftLeft;
    double y;
    double leftCenter;
    double rightCenter;

    if ( out == NULL || original == NULL || map == NULL ||
         original->size() <= 0 ) {
        return;
    }
    const ColorRgb white(1.0, 1.0, 1.0);
    barHeight = RGBColorPalettePainter::getBarHeight(viewportHeight);
    barWidth = RGBColorPalettePainter::getBarWidth(viewportHeight);
    top = (viewportHeight - barHeight) / 2.0;
    rightLeft = viewportWidth - RGBColorPalettePainter::RIGHT_MARGIN - barWidth;
    leftLeft = rightLeft - BAR_GAP - barWidth;

    RGBColorPalettePainter::paintBar(out, original, leftLeft, top, barWidth,
        barHeight);
    RGBColorPalette remapped;
    map->remap(*original, &remapped);
    RGBColorPalettePainter::paintBar(out, &remapped, rightLeft, top, barWidth,
        barHeight);
    y = top / 2.0;
    leftCenter = leftLeft + barWidth / 2.0;
    rightCenter = rightLeft + barWidth / 2.0;
    out->addOverlayLabel(leftCenter, y, "A", white, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    out->addOverlayLabel(rightCenter, y, "B", white, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    addArrow(out, (leftCenter + rightCenter) / 2.0, y);
}

void DoomColorMapPainter::addArrow(Gizmo2DDrawList* out, double x, double y)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double tail = x - ARROW_LENGTH / 2.0;
    const double tip = x + ARROW_LENGTH / 2.0;
    const double neck = tip - ARROW_HEAD_LENGTH;
    double xs[7];
    double ys[7];
    int i;

    xs[0] = tail;
    xs[1] = neck;
    xs[2] = neck;
    xs[3] = tip;
    xs[4] = neck;
    xs[5] = neck;
    xs[6] = tail;
    ys[0] = y - ARROW_SHAFT_HALF_HEIGHT;
    ys[1] = y - ARROW_SHAFT_HALF_HEIGHT;
    ys[2] = y - ARROW_HEAD_HALF_HEIGHT;
    ys[3] = y;
    ys[4] = y + ARROW_HEAD_HALF_HEIGHT;
    ys[5] = y + ARROW_SHAFT_HALF_HEIGHT;
    ys[6] = y + ARROW_SHAFT_HALF_HEIGHT;
    for ( i = 0; i < 7; i++ ) {
        const int next = (i + 1) % 7;
        out->addOverlayLine(xs[i], ys[i], xs[next], ys[next], white,
            ARROW_LINE_WIDTH);
    }
}
