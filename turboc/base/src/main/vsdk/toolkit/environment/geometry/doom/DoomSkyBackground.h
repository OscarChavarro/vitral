#ifndef __DOOM_SKY_BACKGROUND__
#define __DOOM_SKY_BACKGROUND__

#include "java/lang/String.h"

/**
The sky of a map. Floors and ceilings whose flat is `flat` show the sky
instead of a flat, and the sky shows `texture`. The sky is not in the map
lumps: the rules of each game choose it (<game>/environment/geometry/doom).
*/
class DoomSkyBackground
{
  private:
    String flat;
    String texture;

  public:
    DoomSkyBackground();

    DoomSkyBackground(const String &inFlat, const String &inTexture);

    const String &getFlat() const;
    const String &getTexture() const;
};

inline DoomSkyBackground::DoomSkyBackground()
    : flat(), texture()
{
}

inline DoomSkyBackground::DoomSkyBackground(const String &inFlat, const String &inTexture)
    : flat(inFlat), texture(inTexture)
{
}

inline const String &DoomSkyBackground::getFlat() const
{
    return flat;
}

inline const String &DoomSkyBackground::getTexture() const
{
    return texture;
}

#endif
