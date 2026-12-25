#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int DoomColorMapPainter::BAR_GAP;
constexpr int DoomColorMapPainter::FONT_SIZE;
constexpr double DoomColorMapPainter::ARROW_LENGTH;
constexpr double DoomColorMapPainter::ARROW_HEAD_LENGTH;
constexpr double DoomColorMapPainter::ARROW_HEAD_HALF_HEIGHT;
constexpr double DoomColorMapPainter::ARROW_SHAFT_HALF_HEIGHT;
constexpr double DoomColorMapPainter::ARROW_LINE_WIDTH;

void DoomColorMapPainter::paint(Gizmo2DDrawList* outRef,
                                const RGBColorPalette* originalRef,
                                const DoomColorMap& map, int viewportWidth,
                                int viewportHeight)
{
    if ( outRef == nullptr || originalRef == nullptr || originalRef->size() <= 0 ) {
        return;
    }
    const ColorRgb white(1.0, 1.0, 1.0);
    const double barHeight = RGBColorPalettePainter::getBarHeight(viewportHeight);
    const int barWidth = RGBColorPalettePainter::getBarWidth(viewportHeight);
    const double top = (viewportHeight - barHeight) / 2.0;
    const int rightLeft = viewportWidth - RGBColorPalettePainter::RIGHT_MARGIN - barWidth;
    const int leftLeft = rightLeft - BAR_GAP - barWidth;

    RGBColorPalettePainter::paintBar(outRef, originalRef, leftLeft, top, barWidth, barHeight);
    /// OWN: deleted in this function.
    RGBColorPalette* remapped = map.remap(*originalRef);
    RGBColorPalettePainter::paintBar(outRef, remapped, rightLeft, top, barWidth, barHeight);
    delete remapped;
    const double y = top / 2.0;
    const double leftCenter = leftLeft + barWidth / 2.0;
    const double rightCenter = rightLeft + barWidth / 2.0;
    outRef->addOverlayLabel(leftCenter, y, "A", white, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    outRef->addOverlayLabel(rightCenter, y, "B", white, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    addArrow(outRef, (leftCenter + rightCenter) / 2.0, y);
}

void DoomColorMapPainter::addArrow(Gizmo2DDrawList* outRef, double x, double y)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double tail = x - ARROW_LENGTH / 2.0;
    const double tip = x + ARROW_LENGTH / 2.0;
    const double neck = tip - ARROW_HEAD_LENGTH;
    const int count = 7;
    const double xs[count] = {tail, neck, neck, tip, neck, neck, tail};
    const double ys[count] = {
        y - ARROW_SHAFT_HALF_HEIGHT, y - ARROW_SHAFT_HALF_HEIGHT,
        y - ARROW_HEAD_HALF_HEIGHT, y, y + ARROW_HEAD_HALF_HEIGHT,
        y + ARROW_SHAFT_HALF_HEIGHT, y + ARROW_SHAFT_HALF_HEIGHT
    };
    for ( int i = 0; i < count; i++ ) {
        const int next = (i + 1) % count;
        outRef->addOverlayLine(xs[i], ys[i], xs[next], ys[next], white,
            ARROW_LINE_WIDTH);
    }
}
