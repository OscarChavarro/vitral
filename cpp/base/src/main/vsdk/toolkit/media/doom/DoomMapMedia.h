#ifndef __VSDK_DOOM_MAP_MEDIA__
#define __VSDK_DOOM_MAP_MEDIA__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

class RGBColorPalette;

/**
The images a map of the Doom engine shows: the palette, the wall textures
and the flats its sides and sectors name, and its sky texture. Names are
looked for without case, as the engine does; the name of no texture ("-")
and a texture or a flat that the WAD has not give an empty picture.
*/
class DoomMapMedia
{
  private:
    RGBColorPalette *palette;
    java::ArrayList<java::String> textureNames;
    java::ArrayList<DoomPicture> textures;
    java::ArrayList<java::String> flatNames;
    java::ArrayList<DoomPicture> flats;
    DoomPicture sky;
    DoomPicture none;

    static int find(const java::ArrayList<java::String> &names, const java::String &name);

    DoomMapMedia(const DoomMapMedia &other);
    DoomMapMedia &operator=(const DoomMapMedia &other);

  public:
    DoomMapMedia(RGBColorPalette *inPalette, const java::ArrayList<java::String> &inTextureNames,
                 const java::ArrayList<DoomPicture> &inTextures, const java::ArrayList<java::String> &inFlatNames,
                 const java::ArrayList<DoomPicture> &inFlats, const DoomPicture &inSky);
    ~DoomMapMedia();

    const RGBColorPalette &getPalette() const;
    const java::ArrayList<java::String> &getTextureNames() const;
    const java::ArrayList<java::String> &getFlatNames() const;
    const DoomPicture &getTexture(const java::String &name) const;
    const DoomPicture &getFlat(const java::String &name) const;
    const DoomPicture &getSky() const;
};

inline const RGBColorPalette &DoomMapMedia::getPalette() const
{
    return *palette;
}

inline const java::ArrayList<java::String> &DoomMapMedia::getTextureNames() const
{
    return textureNames;
}

inline const java::ArrayList<java::String> &DoomMapMedia::getFlatNames() const
{
    return flatNames;
}

inline const DoomPicture &DoomMapMedia::getSky() const
{
    return sky;
}

#endif
