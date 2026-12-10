#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

DoomMapMedia::DoomMapMedia(RGBColorPalette *inPalette, const ArrayList<String> &inTextureNames,
                           const ArrayList<DoomPicture> &inTextures,
                           const ArrayList<String> &inFlatNames,
                           const ArrayList<DoomPicture> &inFlats,
                           const DoomPicture &inSky)
    : palette(inPalette), textureNames(inTextureNames), textures(inTextures), flatNames(inFlatNames), flats(inFlats),
      sky(inSky), none()
{
}

DoomMapMedia::~DoomMapMedia()
{
    delete palette;
}

long DoomMapMedia::find(const ArrayList<String> &names, const String &name)
{
    for (long i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}

const DoomPicture &DoomMapMedia::getTexture(const String &name) const
{
    const long i = find(textureNames, name);
    return i < 0 ? none : textures.get(i);
}

const DoomPicture &DoomMapMedia::getFlat(const String &name) const
{
    const long i = find(flatNames, name);
    return i < 0 ? none : flats.get(i);
}
