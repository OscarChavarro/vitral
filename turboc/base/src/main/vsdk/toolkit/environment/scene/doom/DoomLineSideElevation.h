#ifndef __DOOM_LINE_SIDE_ELEVATION__
#define __DOOM_LINE_SIDE_ELEVATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"

class DoomMap;
class DoomMapMedia;
class DoomSurface;
class Vector2Di;

/**
The elevation of a side of a line of a map of the Doom engine (an oriented edge): its wall seen from the front, from
inside its sector. It is a rectangle as long as the line and from the floor to the ceiling of the sector, with the start
of the side at the left, and the parts with the images of the side where DoomMapSurfaces places them: the whole wall of a
line of one side, or the upper, the lower and the masked middle parts of a line of two sides. What no part covers is the
opening to the sector behind.

C++ port of Java's `vsdk.toolkit.environment.scene.doom.DoomLineSideElevation`.
*/
class DoomLineSideElevation {
  private:
    long lineSide;
    double length;
    double floor;
    double ceiling;
    ArrayList<DoomLineSideElevationPart> parts;
    // Of the upper, the middle and the lower part, as the side has them
    String textureNames[3];

    static double distance(const Vector2Di &start, double x, double y);

    /**
    A quad of the wall (its corners go from the start at the bottom, as those of DoomMapSurfaces), cut to the floor and
    the ceiling, which a sector behind with a higher floor or a lower ceiling may pass
    */
    void addPart(const Vector2Di &start, const DoomSurface &quad);

  public:
    /**
    @param line the index of the line in DoomMap::getLines()
    @param side its front side (0) or its back side (1), which the line has
    */
    DoomLineSideElevation(const DoomMap &map, const DoomMapMedia &media, long line, long side);

    /**
    The elevation of a side, by its index in DoomMap::getLineSides(), in the first line that has it, owned by the
    caller; NULL when none has
    */
    /// OWN (return): new object; the caller deletes it.
    static DoomLineSideElevation *ofLineSide(const DoomMap &map, const DoomMapMedia &media, long lineSide);

    /**
    The index of the side in DoomMap::getLineSides()
    */
    long getLineSide() const;

    double getLength() const;
    double getFloor() const;
    double getCeiling() const;

    /**
    The height of the sector, 0 for a closed door
    */
    double getHeight() const;

    const ArrayList<DoomLineSideElevationPart> &getParts() const;

    /**
    The name of the texture of a part of the side, as the side has it: "-" for none
    @param sidePart DoomMapDynamicState::UPPER, MIDDLE or LOWER
    */
    const String &getTextureName(long sidePart) const;

    /**
    The height of the middle of what is seen of a part of the side
    @param sidePart DoomMapDynamicState::UPPER, MIDDLE or LOWER
    @return the height in map units, or NaN when nothing of it is seen
    */
    double getCenterOfSidePart(long sidePart) const;
};

#endif
