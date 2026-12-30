#ifndef __DOOM_LINE_SIDE__
#define __DOOM_LINE_SIDE__

#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"

/**
A record of the SIDEDEFS lump: the face of a line towards one sector, with
the textures of its upper, lower and middle parts and the offset of those
textures, in map units. "-" names no texture, as in the WAD.
*/
class DoomLineSide
{
  private:
    Vector2Di textureOffset;
    String upperTexture;
    String lowerTexture;
    String middleTexture;
    long sector;

  public:
    // Only used by ArrayList
    DoomLineSide();

    DoomLineSide(const Vector2Di &inTextureOffset, const String &inUpperTexture,
                 const String &inLowerTexture, const String &inMiddleTexture, long inSector);

    const Vector2Di &getTextureOffset() const;
    const String &getUpperTexture() const;
    const String &getLowerTexture() const;
    const String &getMiddleTexture() const;
    long getSector() const;
};

inline DoomLineSide::DoomLineSide()
    : textureOffset(), upperTexture(), lowerTexture(), middleTexture(), sector()
{
}

inline DoomLineSide::DoomLineSide(const Vector2Di &inTextureOffset, const String &inUpperTexture,
                                  const String &inLowerTexture, const String &inMiddleTexture, long inSector)
    : textureOffset(inTextureOffset), upperTexture(inUpperTexture), lowerTexture(inLowerTexture),
      middleTexture(inMiddleTexture), sector(inSector)
{
}

inline const Vector2Di &DoomLineSide::getTextureOffset() const
{
    return textureOffset;
}

inline const String &DoomLineSide::getUpperTexture() const
{
    return upperTexture;
}

inline const String &DoomLineSide::getLowerTexture() const
{
    return lowerTexture;
}

inline const String &DoomLineSide::getMiddleTexture() const
{
    return middleTexture;
}

/**
Index in DoomMap::getSectors()
*/
inline long DoomLineSide::getSector() const
{
    return sector;
}

#endif
