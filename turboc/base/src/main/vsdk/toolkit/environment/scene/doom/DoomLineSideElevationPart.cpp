#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"

DoomLineSideElevationPart::DoomLineSideElevationPart()
    : image(), start(0.0), end(0.0), bottom(0.0), top(0.0), firstColumn(0.0), lastColumn(0.0), bottomRow(0.0),
      topRow(0.0), scrolling(FALSE), sidePart(DoomMapDynamicState::MIDDLE)
{
}

DoomLineSideElevationPart::DoomLineSideElevationPart(const String &inImage, double inStart, double inEnd,
                                                     double inBottom, double inTop, double inFirstColumn,
                                                     double inLastColumn, double inBottomRow, double inTopRow,
                                                     BOOLEAN inScrolling, long inSidePart)
    : image(inImage), start(inStart), end(inEnd), bottom(inBottom), top(inTop), firstColumn(inFirstColumn),
      lastColumn(inLastColumn), bottomRow(inBottomRow), topRow(inTopRow), scrolling(inScrolling),
      sidePart(inSidePart)
{
}

const String &DoomLineSideElevationPart::getImage() const
{
    return image;
}

double DoomLineSideElevationPart::getStart() const
{
    return start;
}

double DoomLineSideElevationPart::getEnd() const
{
    return end;
}

double DoomLineSideElevationPart::getBottom() const
{
    return bottom;
}

double DoomLineSideElevationPart::getTop() const
{
    return top;
}

double DoomLineSideElevationPart::getFirstColumn() const
{
    return firstColumn;
}

double DoomLineSideElevationPart::getLastColumn() const
{
    return lastColumn;
}

double DoomLineSideElevationPart::getBottomRow() const
{
    return bottomRow;
}

double DoomLineSideElevationPart::getTopRow() const
{
    return topRow;
}

BOOLEAN DoomLineSideElevationPart::isScrolling() const
{
    return scrolling;
}

long DoomLineSideElevationPart::getSidePart() const
{
    return sidePart;
}
