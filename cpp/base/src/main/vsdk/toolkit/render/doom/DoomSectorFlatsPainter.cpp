#include "vsdk/toolkit/render/doom/DoomSectorFlatsPainter.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSector.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSkyBackground.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int DoomSectorFlatsPainter::CEILING;
constexpr int DoomSectorFlatsPainter::FLOOR;
constexpr double DoomSectorFlatsPainter::SIZE_FRACTION;
constexpr int DoomSectorFlatsPainter::MARGIN;
constexpr double DoomSectorFlatsPainter::FRAME_WIDTH;
constexpr int DoomSectorFlatsPainter::FONT_SIZE;
constexpr int DoomSectorFlatsPainter::NAME_HEIGHT;

double DoomSectorFlatsPainter::getSize(int viewportWidth, int viewportHeight)
{
    return SIZE_FRACTION *
        (viewportWidth < viewportHeight ? viewportWidth : viewportHeight);
}

void DoomSectorFlatsPainter::calculateRectangle(int flat, int viewportWidth,
                                                int viewportHeight,
                                                double outRectangleRef[4])
{
    const double size = getSize(viewportWidth, viewportHeight);
    const double top = MARGIN + NAME_HEIGHT + flat * (size + NAME_HEIGHT);
    outRectangleRef[0] = MARGIN;
    outRectangleRef[1] = top;
    outRectangleRef[2] = MARGIN + size;
    outRectangleRef[3] = top + size;
}

void DoomSectorFlatsPainter::calculateTextureCoordinates(
    int width, int height, double outCoordinatesRef[4])
{
    const double side = width < height ? width : height;
    outCoordinatesRef[0] = 0.0;
    outCoordinatesRef[1] = 1.0;
    outCoordinatesRef[2] = side / width;
    outCoordinatesRef[3] = 1.0 - side / height;
}

const java::String& DoomSectorFlatsPainter::getFlatName(
    const DoomSector& sector, int flat)
{
    return flat == CEILING ? sector.getCeilingFlat() : sector.getFloorFlat();
}

bool DoomSectorFlatsPainter::isSky(const DoomSector& sector, int flat,
                                   const DoomSkyBackground& sky)
{
    return !sky.getFlat().isEmpty() &&
        getFlatName(sector, flat).equalsIgnoreCase(sky.getFlat());
}

java::String DoomSectorFlatsPainter::getImageName(
    const DoomSector& sector, int flat, const DoomSkyBackground& sky)
{
    return isSky(sector, flat, sky) ? sky.getTexture() :
        getFlatName(sector, flat);
}

java::String DoomSectorFlatsPainter::getLabel(const DoomSector& sector,
                                              int flat,
                                              const DoomSkyBackground& sky)
{
    const java::String& name = getFlatName(sector, flat);
    return java::String(flat == CEILING ? "Ceiling: " : "Floor: ") +
        (name.isEmpty() ? java::String("-") : name) +
        (isSky(sector, flat, sky) ?
            java::String(" (sky ") + sky.getTexture() + ")" : java::String());
}

void DoomSectorFlatsPainter::paintBackground(Gizmo2DDrawList* outRef,
                                             int viewportWidth,
                                             int viewportHeight)
{
    for ( int flat = CEILING; flat <= FLOOR; flat++ ) {
        double r[4];
        calculateRectangle(flat, viewportWidth, viewportHeight, r);
        outRef->addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1],
            ColorRgb(0.35, 0.35, 0.35));
    }
}

void DoomSectorFlatsPainter::paintFrame(
    Gizmo2DDrawList* outRef, const DoomSector& sector,
    const DoomSkyBackground& sky, int viewportWidth, int viewportHeight,
    const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const ColorRgb yellow(1.0, 1.0, 0.0);
    for ( int flat = CEILING; flat <= FLOOR; flat++ ) {
        double r[4];
        calculateRectangle(flat, viewportWidth, viewportHeight, r);
        outRef->addOverlayLine(r[0], r[1], r[2], r[1], yellow, FRAME_WIDTH);
        outRef->addOverlayLine(r[2], r[1], r[2], r[3], yellow, FRAME_WIDTH);
        outRef->addOverlayLine(r[2], r[3], r[0], r[3], yellow, FRAME_WIDTH);
        outRef->addOverlayLine(r[0], r[3], r[0], r[1], yellow, FRAME_WIDTH);
        const java::String label = getLabel(sector, flat, sky);
        const double width = measurerRef->getTextWidth(label, FONT_SIZE);
        const double center = r[1] - NAME_HEIGHT / 2.0;
        outRef->addOverlayRectangle(r[0] - 4.0, center - (NAME_HEIGHT - 6) / 2.0,
            width + 8.0, NAME_HEIGHT - 6, ColorRgb(0.0, 0.0, 0.0));
        outRef->addOverlayLabel(r[0] + width / 2.0, center, label, yellow,
            FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
    }
}
