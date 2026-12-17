#ifndef __DOOM_LINE_SIDE_ELEV_PART__
#define __DOOM_LINE_SIDE_ELEV_PART__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A rectangle of a wall seen from the front (DoomLineSideElevation): its place along the wall and in height, in map units,
and the texels of its image at its corners. The column goes from firstColumn to lastColumn with the length of the wall,
and the row from bottomRow to topRow with the height; they repeat with the size of the image, and those of a scrolling
part are one column further at each tic.

C++ port of Java's `vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart`.
C++ port note: the default one, which the lists need, is an empty middle part without image.
*/
class DoomLineSideElevationPart {
  private:
    String image;
    double start;
    double end;
    double bottom;
    double top;
    double firstColumn;
    double lastColumn;
    double bottomRow;
    double topRow;
    BOOLEAN scrolling;
    long sidePart;

  public:
    // Only used by ArrayList
    DoomLineSideElevationPart();
    DoomLineSideElevationPart(const String &inImage, double inStart, double inEnd, double inBottom, double inTop,
                              double inFirstColumn, double inLastColumn, double inBottomRow, double inTopRow,
                              BOOLEAN inScrolling, long inSidePart);

    /**
    The name of its wall texture, or empty when the side has none there
    */
    const String &getImage() const;

    /**
    The distances of its ends from the start of the side
    */
    double getStart() const;
    double getEnd() const;

    double getBottom() const;
    double getTop() const;
    double getFirstColumn() const;
    double getLastColumn() const;
    double getBottomRow() const;
    double getTopRow() const;
    BOOLEAN isScrolling() const;

    /**
    The part of the side that it belongs to: DoomMapDynamicState::UPPER, MIDDLE or LOWER
    */
    long getSidePart() const;
};

#endif
