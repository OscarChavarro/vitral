#include "vsdk/toolkit/render/RGBColorPalettePainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double RGBColorPalettePainter::HEIGHT_FRACTION;
constexpr int RGBColorPalettePainter::MINIMUM_BAR_WIDTH;
constexpr double RGBColorPalettePainter::BAR_WIDTH_FRACTION;
constexpr int RGBColorPalettePainter::RIGHT_MARGIN;
constexpr int RGBColorPalettePainter::BORDER_GAP;
constexpr double RGBColorPalettePainter::BORDER_WIDTH;
constexpr int RGBColorPalettePainter::TRIANGLE_SIZE;
constexpr int RGBColorPalettePainter::TRIANGLE_GAP;
constexpr int RGBColorPalettePainter::FONT_SIZE;
constexpr int RGBColorPalettePainter::CODE_GAP;

void RGBColorPalettePainter::paint(Gizmo2DDrawList* outRef,
                                   const RGBColorPalette* paletteRef,
                                   const java::String& name,
                                   int selectedColor, int viewportWidth,
                                   int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer& measurer)
{
    if ( outRef == nullptr || paletteRef == nullptr ) {
        return;
    }
    const int count = paletteRef->size();
    if ( count <= 0 ) {
        return;
    }
    const ColorRgb white(1.0, 1.0, 1.0);
    const ColorRgb black(0.0, 0.0, 0.0);
    const double barHeight = getBarHeight(viewportHeight);
    const int barWidth = getBarWidth(viewportHeight);
    const double top = (viewportHeight - barHeight) / 2.0;
    const int left = viewportWidth - RIGHT_MARGIN - barWidth;
    const double band = barHeight / count;

    paintBar(outRef, paletteRef, left, top, barWidth, barHeight);
    const bool selected = selectedColor >= 0 && selectedColor < count;
    const double y = top + (selectedColor + 0.5) * band;
    if ( selected ) {
        addPointers(outRef, left, barWidth, y);
    }
    outRef->addOverlayLabel(left + barWidth / 2.0, top / 2.0, name, white,
        FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
    if ( selected ) {
        /// OWN: deleted in this function.
        const ColorRgb* color = paletteRef->getColorAt(selectedColor);
        const java::String code = colorCode(color != nullptr ? *color : black);
        delete color;
        const double right = left - BORDER_GAP - TRIANGLE_GAP - TRIANGLE_SIZE -
            CODE_GAP;
        outRef->addOverlayLabel(
            right - measurer.getTextWidth(code, FONT_SIZE) / 2.0, y, code,
            white, FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
    }
}

java::String RGBColorPalettePainter::colorCode(const ColorRgb& color)
{
    char code[8];
    code[0] = '#';
    hexByte(color.r(), code + 1);
    hexByte(color.g(), code + 3);
    hexByte(color.b(), code + 5);
    code[7] = '\0';
    return java::String(code);
}

double RGBColorPalettePainter::getBarHeight(int viewportHeight)
{
    return viewportHeight * HEIGHT_FRACTION;
}

int RGBColorPalettePainter::getBarWidth(int viewportHeight)
{
    return java::Math::max(MINIMUM_BAR_WIDTH,
        static_cast<int>(java::Math::round(viewportHeight * BAR_WIDTH_FRACTION)));
}

void RGBColorPalettePainter::paintBar(Gizmo2DDrawList* outRef,
                                      const RGBColorPalette* paletteRef,
                                      int left, double top, int barWidth,
                                      double barHeight)
{
    if ( outRef == nullptr || paletteRef == nullptr ) {
        return;
    }
    const int count = paletteRef->size();
    if ( count <= 0 ) {
        return;
    }
    const ColorRgb black(0.0, 0.0, 0.0);
    const double band = barHeight / count;
    for ( int i = 0; i < count; i++ ) {
        const long y0 = java::Math::round(top + i * band);
        const long y1 = java::Math::round(top + (i + 1) * band);
        /// OWN: deleted in this function.
        const ColorRgb* color = paletteRef->getColorAt(i);
        outRef->addOverlayRectangle(left, static_cast<double>(y0), barWidth,
            y1 - y0 > 1 ? static_cast<double>(y1 - y0) : 1.0,
            color != nullptr ? *color : black);
        delete color;
    }
    addFrame(outRef, left - BORDER_GAP, top - BORDER_GAP,
        barWidth + 2 * BORDER_GAP, barHeight + 2 * BORDER_GAP);
}

void RGBColorPalettePainter::hexByte(double component, char* outRef)
{
    static const char digits[] = "0123456789ABCDEF";
    long value = java::Math::round(component * 255.0);
    if ( value < 0 ) {
        value = 0;
    }
    if ( value > 255 ) {
        value = 255;
    }
    outRef[0] = digits[value / 16];
    outRef[1] = digits[value % 16];
}

void RGBColorPalettePainter::addFrame(Gizmo2DDrawList* outRef, double x,
                                      double y, double width, double height)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double right = x + width;
    const double bottom = y + height;
    outRef->addOverlayLine(x, y, right, y, white, BORDER_WIDTH);
    outRef->addOverlayLine(right, y, right, bottom, white, BORDER_WIDTH);
    outRef->addOverlayLine(right, bottom, x, bottom, white, BORDER_WIDTH);
    outRef->addOverlayLine(x, bottom, x, y, white, BORDER_WIDTH);
}

void RGBColorPalettePainter::addPointers(Gizmo2DDrawList* outRef, int left,
                                         int barWidth, double y)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double half = TRIANGLE_SIZE / 2.0;
    const double before = left - BORDER_GAP - TRIANGLE_GAP;
    const double after = left + barWidth + BORDER_GAP + TRIANGLE_GAP;
    java::ArrayList<double> ys;
    ys.add(y - half);
    ys.add(y);
    ys.add(y + half);
    java::ArrayList<double> beforeXs;
    beforeXs.add(before - TRIANGLE_SIZE);
    beforeXs.add(before);
    beforeXs.add(before - TRIANGLE_SIZE);
    outRef->addPolygon(beforeXs, ys, 0.0, white, 1.0);
    java::ArrayList<double> afterXs;
    afterXs.add(after + TRIANGLE_SIZE);
    afterXs.add(after);
    afterXs.add(after + TRIANGLE_SIZE);
    outRef->addPolygon(afterXs, ys, 0.0, white, 1.0);
}
