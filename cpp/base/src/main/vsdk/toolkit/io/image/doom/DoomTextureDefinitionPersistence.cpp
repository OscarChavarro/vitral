#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"

bool DoomTextureDefinitionPersistence::hasSizes(const DoomLumpBytes &lump, int count, int textureSize, int patchSize,
                                                int countOffset)
{
    for (int i = 0; i + 1 < count; i++)
    {
        const int position = lump.readInt(4 + 4 * i);
        const int next = lump.readInt(4 + 4 * (i + 1));
        if (position < 0 || position + countOffset + 2 > lump.size() ||
            next - position != textureSize + patchSize * lump.readShort(position + countOffset))
        {
            return false;
        }
    }
    return true;
}

java::ArrayList<java::String> DoomTextureDefinitionPersistence::importPatchNames(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DoomTextureDefinitionPersistence", "java.lang.String", "patch names");
    const int count = lump.readInt(0);
    if (count < 0 || 4 + 8L * count > lump.size())
    {
        lump.fail("the count of patch names is not valid");
    }
    java::ArrayList<java::String> names;
    for (int i = 0; i < count; i++)
    {
        names.add(lump.readName(4 + 8 * i));
    }
    return names;
}

java::ArrayList<DoomTextureDefinition> DoomTextureDefinitionPersistence::importTextureDefinitions(
    PersistenceElement &in, int length, const java::ArrayList<java::String> &patchNames)
{
    const DoomLumpBytes lump(in, length, "DoomTextureDefinitionPersistence",
                             "vsdk.toolkit.media.doom.DoomTextureDefinition", "textures");
    const int count = lump.readInt(0);
    if (count < 0 || 4 + 4L * count > lump.size())
    {
        lump.fail("the count of textures is not valid");
    }
    // Doom, Heretic and Hexen have the count of patches at 20, Strife at 16
    const bool strife = !hasSizes(lump, count, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE, 20) &&
                        hasSizes(lump, count, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE, 16);
    const int textureSize = strife ? STRIFE_TEXTURE_SIZE : DOOM_TEXTURE_SIZE;
    const int patchSize = strife ? STRIFE_PATCH_SIZE : DOOM_PATCH_SIZE;
    java::ArrayList<DoomTextureDefinition> textures;
    for (int i = 0; i < count; i++)
    {
        const int position = lump.readInt(4 + 4 * i);
        const int patchCount = lump.readShort(position + textureSize - 2);
        java::ArrayList<DoomPatchPlacement> patches;
        for (int p = 0; p < patchCount; p++)
        {
            const int record = position + textureSize + patchSize * p;
            const int patch = lump.readShort(record + 4);
            if (patch < 0 || patch >= patchNames.size())
            {
                lump.fail("a texture refers to a patch that PNAMES has not");
            }
            patches.add(DoomPatchPlacement(patchNames.get(patch), lump.readShort(record), lump.readShort(record + 2)));
        }
        textures.add(DoomTextureDefinition(lump.readName(position), lump.readShort(position + 12),
                                           lump.readShort(position + 14), patches));
    }
    return textures;
}
