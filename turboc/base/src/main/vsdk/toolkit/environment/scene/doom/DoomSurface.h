#ifndef __VSDK_DOOM_SURFACE__
#define __VSDK_DOOM_SURFACE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.

Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image. Those of a scrolling surface move: at each tic the
image is one column further, so that it goes to the left.
*/
class DoomSurface
{
  public:
    enum { FLOOR = 0 };
    enum { CEILING = 1 };
    enum { WALL = 2 };
    enum { NO_SIDE_PART = -1 };

  private:
    long kind;
    String image;
    long lightLevel;
    ArrayList<Vector3Dd> vertices;
    ArrayList<Vector2Dd> texels;
    BOOLEAN scrolling;
    long sidePart;

  public:
    // Only used by ArrayList
    DoomSurface();
    DoomSurface(long inKind, const String &inImage, long inLightLevel, const ArrayList<Vector3Dd> &inVertices,
                const ArrayList<Vector2Dd> &inTexels);
    DoomSurface(long inKind, const String &inImage, long inLightLevel, const ArrayList<Vector3Dd> &inVertices,
                const ArrayList<Vector2Dd> &inTexels, BOOLEAN inScrolling, long inSidePart);

    long getKind() const;
    BOOLEAN isFlat() const;
    const String &getImage() const;
    long getLightLevel() const;
    const ArrayList<Vector3Dd> &getVertices() const;
    const ArrayList<Vector2Dd> &getTexels() const;
    BOOLEAN isScrolling() const;
    long getSidePart() const;
};

inline DoomSurface::DoomSurface()
    : kind(FLOOR), image(), lightLevel(0), vertices(), texels(), scrolling(FALSE), sidePart(NO_SIDE_PART)
{
}

/**
vertices and texels have the same size
*/
inline DoomSurface::DoomSurface(long inKind, const String &inImage, long inLightLevel,
                                const ArrayList<Vector3Dd> &inVertices,
                                const ArrayList<Vector2Dd> &inTexels)
    : kind(inKind), image(inImage), lightLevel(inLightLevel), vertices(inVertices), texels(inTexels),
      scrolling(FALSE), sidePart(NO_SIDE_PART)
{
}

/**
The same, for a wall: whether its image scrolls, and the part of its side that it is
*/
inline DoomSurface::DoomSurface(long inKind, const String &inImage, long inLightLevel,
                                const ArrayList<Vector3Dd> &inVertices,
                                const ArrayList<Vector2Dd> &inTexels, BOOLEAN inScrolling, long inSidePart)
    : kind(inKind), image(inImage), lightLevel(inLightLevel), vertices(inVertices), texels(inTexels),
      scrolling(inScrolling), sidePart(inSidePart)
{
}

inline long DoomSurface::getKind() const
{
    return kind;
}

/**
Whether its image is a flat (floors and ceilings) or a wall texture
*/
inline BOOLEAN DoomSurface::isFlat() const
{
    return kind != WALL;
}

inline const String &DoomSurface::getImage() const
{
    return image;
}

inline long DoomSurface::getLightLevel() const
{
    return lightLevel;
}

inline const ArrayList<Vector3Dd> &DoomSurface::getVertices() const
{
    return vertices;
}

inline const ArrayList<Vector2Dd> &DoomSurface::getTexels() const
{
    return texels;
}

inline BOOLEAN DoomSurface::isScrolling() const
{
    return scrolling;
}

/**
The part of its side that a wall is (DoomMapDynamicState::UPPER, MIDDLE or LOWER), or NO_SIDE_PART
*/
inline long DoomSurface::getSidePart() const
{
    return sidePart;
}

#endif
