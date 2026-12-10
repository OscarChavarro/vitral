#ifndef __VSDK_DOOM_SURFACE__
#define __VSDK_DOOM_SURFACE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.

Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image.
*/
class DoomSurface
{
  public:
    enum { FLOOR = 0 };
    enum { CEILING = 1 };
    enum { WALL = 2 };

  private:
    long kind;
    String image;
    long lightLevel;
    ArrayList<Vector3Dd> vertices;
    ArrayList<Vector2Dd> texels;

  public:
    DoomSurface();
    DoomSurface(long inKind, const String &inImage, long inLightLevel, const ArrayList<Vector3Dd> &inVertices,
                const ArrayList<Vector2Dd> &inTexels);

    long getKind() const;
    BOOLEAN isFlat() const;
    const String &getImage() const;
    long getLightLevel() const;
    const ArrayList<Vector3Dd> &getVertices() const;
    const ArrayList<Vector2Dd> &getTexels() const;
};

inline DoomSurface::DoomSurface()
    : kind(FLOOR), image(), lightLevel(0), vertices(), texels()
{
}

/**
vertices and texels have the same size
*/
inline DoomSurface::DoomSurface(long inKind, const String &inImage, long inLightLevel,
                                const ArrayList<Vector3Dd> &inVertices,
                                const ArrayList<Vector2Dd> &inTexels)
    : kind(inKind), image(inImage), lightLevel(inLightLevel), vertices(inVertices), texels(inTexels)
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

#endif
