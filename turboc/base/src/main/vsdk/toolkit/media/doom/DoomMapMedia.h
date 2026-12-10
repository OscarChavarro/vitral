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
    ArrayList<String> textureNames;
    ArrayList<DoomPicture> textures;
    ArrayList<String> flatNames;
    ArrayList<DoomPicture> flats;
    DoomPicture sky;
    DoomPicture none;

    static long find(const ArrayList<String> &names, const String &name);

    DoomMapMedia(const DoomMapMedia &other);
    DoomMapMedia &operator=(const DoomMapMedia &other);

  public:
    DoomMapMedia(RGBColorPalette *inPalette, const ArrayList<String> &inTextureNames,
                 const ArrayList<DoomPicture> &inTextures, const ArrayList<String> &inFlatNames,
                 const ArrayList<DoomPicture> &inFlats, const DoomPicture &inSky);
    ~DoomMapMedia();

    const RGBColorPalette &getPalette() const;
    const ArrayList<String> &getTextureNames() const;
    const ArrayList<String> &getFlatNames() const;
    const DoomPicture &getTexture(const String &name) const;
    const DoomPicture &getFlat(const String &name) const;
    const DoomPicture &getSky() const;
};

inline const RGBColorPalette &DoomMapMedia::getPalette() const
{
    return *palette;
}

inline const ArrayList<String> &DoomMapMedia::getTextureNames() const
{
    return textureNames;
}

inline const ArrayList<String> &DoomMapMedia::getFlatNames() const
{
    return flatNames;
}

inline const DoomPicture &DoomMapMedia::getSky() const
{
    return sky;
}

#endif
