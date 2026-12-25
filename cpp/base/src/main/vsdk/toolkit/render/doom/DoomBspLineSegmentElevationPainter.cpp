#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double DoomBspLineSegmentElevationPainter::SPAN_WIDTH;
constexpr double DoomBspLineSegmentElevationPainter::CUT_WIDTH;
constexpr double DoomBspLineSegmentElevationPainter::VEIL_OPACITY;
constexpr int DoomBspLineSegmentElevationPainter::NAME_GAP;

namespace {

const ColorRgb WHITE(1.0, 1.0, 1.0);
const ColorRgb CYAN(0.0, 1.0, 1.0);
const ColorRgb BLACK(0.0, 0.0, 0.0);

}

void DoomBspLineSegmentElevationPainter::calculateSpanRectangle(
    const DoomBspLineSegmentElevation& elevation, int viewportWidth,
    int viewportHeight, double outRectangleRef[4])
{
    const DoomLineSideElevation& side = elevation.getSide();
    const double scale = DoomLineSideElevationPainter::getScale(
        side, viewportWidth, viewportHeight);
    const double left = DoomLineSideElevationPainter::getLeft(
        side, viewportWidth, scale);
    const double top = DoomLineSideElevationPainter::MARGIN +
        DoomLineSideElevationPainter::NAME_HEIGHT;
    outRectangleRef[0] = left + elevation.getSpanStart() * scale;
    outRectangleRef[1] = top;
    outRectangleRef[2] = left + elevation.getSpanEnd() * scale;
    outRectangleRef[3] = top + side.getHeight() * scale;
}

void DoomBspLineSegmentElevationPainter::paintSpan(
    Gizmo2DDrawList* outRef, const DoomBspLineSegmentElevation& elevation,
    int viewportWidth, int viewportHeight,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const DoomLineSideElevation& side = elevation.getSide();
    const double scale = DoomLineSideElevationPainter::getScale(
        side, viewportWidth, viewportHeight);
    const double left = DoomLineSideElevationPainter::getLeft(
        side, viewportWidth, scale);
    const double right = left + side.getLength() * scale;
    double span[4];
    calculateSpanRectangle(elevation, viewportWidth, viewportHeight, span);

    addVeil(outRef, left, span[1], span[0], span[3]);
    addVeil(outRef, span[2], span[1], right, span[3]);
    for ( int i = 0; i < elevation.getCuts().size(); i++ ) {
        const double x = left + elevation.getCuts().get(i) * scale;
        outRef->addOverlayLine(x, span[1], x, span[3], CYAN, CUT_WIDTH);
    }
    outRef->addOverlayLine(span[0], span[1], span[2], span[1], WHITE, SPAN_WIDTH);
    outRef->addOverlayLine(span[2], span[1], span[2], span[3], WHITE, SPAN_WIDTH);
    outRef->addOverlayLine(span[2], span[3], span[0], span[3], WHITE, SPAN_WIDTH);
    outRef->addOverlayLine(span[0], span[3], span[0], span[1], WHITE, SPAN_WIDTH);

    const java::String name = getName(elevation);
    const double half = measurerRef->getTextWidth(
        name, DoomLineSideElevationPainter::FONT_SIZE) / 2.0;
    const double center = (span[0] + span[2]) / 2.0;
    const double limit = viewportWidth - DoomLineSideElevationPainter::MARGIN;
    outRef->addOverlayLabel(center + half > limit ? limit - half : center,
        span[3] + NAME_GAP + measurerRef->getTextHeight(
            DoomLineSideElevationPainter::FONT_SIZE) / 2.0,
        name, WHITE, DoomLineSideElevationPainter::FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomBspLineSegmentElevationPainter::addVeil(Gizmo2DDrawList* outRef,
                                                 double left, double top,
                                                 double right, double bottom)
{
    if ( right - left <= 0.0 || bottom - top <= 0.0 ) {
        return;
    }
    java::ArrayList<double> xs;
    xs.add(left);
    xs.add(right);
    xs.add(right);
    xs.add(left);
    java::ArrayList<double> ys;
    ys.add(top);
    ys.add(top);
    ys.add(bottom);
    ys.add(bottom);
    outRef->addPolygon(xs, ys, 0.0, BLACK, VEIL_OPACITY);
}

java::String DoomBspLineSegmentElevationPainter::getName(
    const DoomBspLineSegmentElevation& elevation)
{
    return java::String("seg[") +
        java::String::valueOf(elevation.getLineSegment()) + "]  offset " +
        java::String::valueOf(elevation.getOffset()) + ", length " +
        java::String::valueOf(java::Math::round(elevation.getSpanLength()));
}
