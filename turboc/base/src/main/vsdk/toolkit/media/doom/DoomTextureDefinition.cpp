#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

DoomTextureDefinition::DoomTextureDefinition()
    : name(), width(0), height(0), patches()
{
}

DoomTextureDefinition::DoomTextureDefinition(const String &inName, long inWidth, long inHeight,
                                             const ArrayList<DoomPatchPlacement> &inPatches)
    : name(inName), width(inWidth), height(inHeight), patches(inPatches)
{
}

DoomPicture DoomTextureDefinition::compose(const ArrayList<DoomPicture> &pictures) const
{
    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    for (long i = 0; i < width * height; i++)
    {
        indexes.add(0);
        opaque.add(0);
    }
    for (long p = 0; p < patches.size() && p < pictures.size(); p++)
    {
        const DoomPicture &picture = pictures.get(p);
        const DoomPatchPlacement &placement = patches.get(p);
        for (long y = 0; y < picture.getHeight(); y++)
        {
            const long ty = placement.getOriginY() + y;
            for (long x = 0; x < picture.getWidth(); x++)
            {
                const long tx = placement.getOriginX() + x;
                if (tx < 0 || tx >= width || ty < 0 || ty >= height || !picture.isOpaque(x, y))
                {
                    continue;
                }
                indexes.set(ty * width + tx, ((unsigned char)(picture.getIndex(x, y))));
                opaque.set(ty * width + tx, 1);
            }
        }
    }
    return DoomPicture(width, height, 0, 0, indexes, opaque);
}
