#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomBspLineSegmentElevationPainter::SPAN_WIDTH = 4.0;
const double DoomBspLineSegmentElevationPainter::CUT_WIDTH = 2.0;
const double DoomBspLineSegmentElevationPainter::VEIL_OPACITY = 0.65;

void DoomBspLineSegmentElevationPainter::calculateSpanRectangle(
    const DoomBspLineSegmentElevation& elevation, int viewportWidth,
    int viewportHeight, double outRectangleRef[4])
{
    const DoomLineSideElevation& side = elevation.getSide();
    const double scale = DoomLineSideElevationPainter::getScale(side,
        viewportWidth, viewportHeight);
    const double left = DoomLineSideElevationPainter::getLeft(side,
        viewportWidth, scale);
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
    long i;
    double span[4];
    const ColorRgb white(1.0, 1.0, 1.0);
    const ColorRgb cyan(0.0, 1.0, 1.0);
    const DoomLineSideElevation& side = elevation.getSide();
    const double scale = DoomLineSideElevationPainter::getScale(side,
        viewportWidth, viewportHeight);
    const double left = DoomLineSideElevationPainter::getLeft(side,
        viewportWidth, scale);
    const double right = left + side.getLength() * scale;

    calculateSpanRectangle(elevation, viewportWidth, viewportHeight, span);
    addVeil(outRef, left, span[1], span[0], span[3]);
    addVeil(outRef, span[2], span[1], right, span[3]);
    for ( i = 0; i < elevation.getCuts().size(); i++ ) {
        const double x = left + elevation.getCuts().get(i) * scale;
        outRef->addOverlayLine(x, span[1], x, span[3], cyan, CUT_WIDTH);
    }
    outRef->addOverlayLine(span[0], span[1], span[2], span[1], white, SPAN_WIDTH);
    outRef->addOverlayLine(span[2], span[1], span[2], span[3], white, SPAN_WIDTH);
    outRef->addOverlayLine(span[2], span[3], span[0], span[3], white, SPAN_WIDTH);
    outRef->addOverlayLine(span[0], span[3], span[0], span[1], white, SPAN_WIDTH);

    const String name = getName(elevation);
    const double half = measurerRef->getTextWidth(name,
        DoomLineSideElevationPainter::FONT_SIZE) / 2.0;
    const double center = (span[0] + span[2]) / 2.0;
    const double limit = viewportWidth - DoomLineSideElevationPainter::MARGIN;
    outRef->addOverlayLabel(center + half > limit ? limit - half : center,
        span[3] + NAME_GAP + measurerRef->getTextHeight(
            DoomLineSideElevationPainter::FONT_SIZE) / 2.0,
        name, white, DoomLineSideElevationPainter::FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomBspLineSegmentElevationPainter::addVeil(Gizmo2DDrawList* outRef,
                                                  double left, double top,
                                                  double right, double bottom)
{
    ArrayList<double> x;
    ArrayList<double> y;

    if ( right - left <= 0.0 || bottom - top <= 0.0 ) {
        return;
    }
    x.add(left);
    x.add(right);
    x.add(right);
    x.add(left);
    y.add(top);
    y.add(top);
    y.add(bottom);
    y.add(bottom);
    outRef->addPolygon(x, y, 0.0, ColorRgb(0.0, 0.0, 0.0), VEIL_OPACITY);
}

String DoomBspLineSegmentElevationPainter::getName(
    const DoomBspLineSegmentElevation& elevation)
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String name("seg[");

    name += String::valueOf(elevation.getLineSegment());
    name += "]  offset ";
    name += String::valueOf(elevation.getOffset());
    name += ", length ";
    name += String::valueOf(Math::round(elevation.getSpanLength()));
    return name;
}
