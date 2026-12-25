#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomLineSideElevationPainter::WIDTH_FRACTION = 0.3;
const double DoomLineSideElevationPainter::HEIGHT_FRACTION = 0.6;
const double DoomLineSideElevationPainter::FRAME_WIDTH = 3.0;
const char* const DoomLineSideElevationPainter::OPENING = "opening";

double DoomLineSideElevationPainter::getScale(
    const DoomLineSideElevation& elevation, int viewportWidth,
    int viewportHeight)
{
    const double byWidth = elevation.getLength() > 0.0 ?
        viewportWidth * WIDTH_FRACTION / elevation.getLength() : 0.0;
    const double byHeight = elevation.getHeight() > 0.0 ?
        viewportHeight * HEIGHT_FRACTION / elevation.getHeight() : byWidth;

    return byWidth < byHeight ? byWidth : byHeight;
}

double DoomLineSideElevationPainter::getLeft(
    const DoomLineSideElevation& elevation, int viewportWidth, double scale)
{
    return viewportWidth - MARGIN - elevation.getLength() * scale;
}

void DoomLineSideElevationPainter::calculateRectangle(
    const DoomLineSideElevation& elevation,
    const DoomLineSideElevationPart& part, int viewportWidth,
    int viewportHeight, double outRectangleRef[4])
{
    const double scale = getScale(elevation, viewportWidth, viewportHeight);
    const double left = getLeft(elevation, viewportWidth, scale);
    const double top = MARGIN + NAME_HEIGHT;

    outRectangleRef[0] = left + part.getStart() * scale;
    outRectangleRef[1] = top + (elevation.getCeiling() - part.getTop()) * scale;
    outRectangleRef[2] = left + part.getEnd() * scale;
    outRectangleRef[3] =
        top + (elevation.getCeiling() - part.getBottom()) * scale;
}

void DoomLineSideElevationPainter::calculateTextureCoordinates(
    const DoomLineSideElevationPart& part, int width, int height, long tic,
    double outCoordinatesRef[4])
{
    const double scroll = part.isScrolling() ? (double)(tic % width) : 0.0;

    outCoordinatesRef[0] = (part.getFirstColumn() + scroll) / width;
    outCoordinatesRef[1] = 1.0 - part.getTopRow() / height;
    outCoordinatesRef[2] = (part.getLastColumn() + scroll) / width;
    outCoordinatesRef[3] = 1.0 - part.getBottomRow() / height;
}

void DoomLineSideElevationPainter::paintBackground(
    Gizmo2DDrawList* outRef, const DoomLineSideElevation& elevation,
    int viewportWidth, int viewportHeight)
{
    long i;
    const double scale = getScale(elevation, viewportWidth, viewportHeight);

    outRef->addOverlayRectangle(getLeft(elevation, viewportWidth, scale),
        MARGIN + NAME_HEIGHT, elevation.getLength() * scale,
        elevation.getHeight() * scale, ColorRgb(0.0, 0.0, 0.0));
    for ( i = 0; i < elevation.getParts().size(); i++ ) {
        if ( elevation.getParts().get(i).getImage().isEmpty() ) {
            double r[4];
            calculateRectangle(elevation, elevation.getParts().get(i),
                viewportWidth, viewportHeight, r);
            outRef->addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1],
                ColorRgb(0.35, 0.35, 0.35));
        }
    }
}

void DoomLineSideElevationPainter::paintFrame(
    Gizmo2DDrawList* outRef, const DoomLineSideElevation& elevation,
    int viewportWidth, int viewportHeight,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    double heights[3];
    const ColorRgb yellow(1.0, 1.0, 0.0);
    const double scale = getScale(elevation, viewportWidth, viewportHeight);
    const double left = getLeft(elevation, viewportWidth, scale);
    const double right = viewportWidth - MARGIN;
    const double top = MARGIN + NAME_HEIGHT;
    const double bottom = top + elevation.getHeight() * scale;

    outRef->addOverlayLine(left, top, right, top, yellow, FRAME_WIDTH);
    outRef->addOverlayLine(right, top, right, bottom, yellow, FRAME_WIDTH);
    outRef->addOverlayLine(right, bottom, left, bottom, yellow, FRAME_WIDTH);
    outRef->addOverlayLine(left, bottom, left, top, yellow, FRAME_WIDTH);

    const String name = getName(elevation);
    const double half = measurerRef->getTextWidth(name, FONT_SIZE) / 2.0;
    const double center = (left + right) / 2.0;
    outRef->addOverlayLabel(center + half > right ? right - half : center,
        MARGIN + NAME_HEIGHT / 2.0, name, yellow, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    calculateTextureNameHeights(elevation, scale, heights);
    paintTextureNames(outRef, elevation, left, heights, measurerRef);
    if ( elevation.getParts().isEmpty() ) {
        outRef->addOverlayLabel(center, (top + bottom) / 2.0, String(OPENING),
            yellow, FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
    }
}

/**
C++ port note: no comparison nor operation with NaN, whose result Turbo C++
3.0 does not define
*/
void DoomLineSideElevationPainter::calculateTextureNameHeights(
    const DoomLineSideElevation& elevation, double scale,
    double outHeightsRef[3])
{
    int i;
    double least = 0.0;

    for ( i = DoomMapDynamicState::UPPER; i <= DoomMapDynamicState::LOWER;
          i++ ) {
        outHeightsRef[i] = elevation.getCenterOfSidePart(i);
        if ( Double::isNaN(outHeightsRef[i]) ) {
            continue;
        }
        const double center = MARGIN + NAME_HEIGHT +
            (elevation.getCeiling() - outHeightsRef[i]) * scale;
        outHeightsRef[i] = center < least ? least : center;
        least = outHeightsRef[i] + NAME_STEP;
    }
}

void DoomLineSideElevationPainter::paintTextureNames(
    Gizmo2DDrawList* outRef, const DoomLineSideElevation& elevation, double left,
    const double heightsRef[3],
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    int i;

    for ( i = DoomMapDynamicState::UPPER; i <= DoomMapDynamicState::LOWER;
          i++ ) {
        if ( Double::isNaN(heightsRef[i]) ) {
            continue;
        }
        const String& name = elevation.getTextureName(i);
        const double width = measurerRef->getTextWidth(name, FONT_SIZE);
        const double right = left - NAME_GAP;
        outRef->addOverlayRectangle(right - width - 4.0,
            heightsRef[i] - NAME_STEP / 2.0, width + 8.0, NAME_STEP,
            ColorRgb(0.0, 0.0, 0.0));
        outRef->addOverlayLabel(right - width / 2.0, heightsRef[i], name,
            ColorRgb(1.0, 1.0, 0.0), FONT_SIZE,
            Gizmo2DDrawList::Alignment::CENTER);
    }
}

String DoomLineSideElevationPainter::getName(
    const DoomLineSideElevation& elevation)
{
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String name("sideDef[");

    name += String::valueOf(elevation.getLineSide());
    name += "]  ";
    name += String::valueOf(Math::round(elevation.getLength()));
    name += " x ";
    name += String::valueOf(Math::round(elevation.getHeight()));
    return name;
}
