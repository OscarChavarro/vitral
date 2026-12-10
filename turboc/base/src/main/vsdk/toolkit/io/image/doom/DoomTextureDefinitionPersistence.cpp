#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"

BOOLEAN DoomTextureDefinitionPersistence::hasSizes(const DoomLumpBytes &lump, long count, long textureSize,
                                                   long patchSize, long countOffset)
{
    long i;

    for (i = 0; i + 1 < count; i++)
    {
        const long position = lump.readInt(4 + 4 * i);
        const long next = lump.readInt(4 + 4 * (i + 1));

        if (position < 0 || position + countOffset + 2 > lump.size() ||
            next - position != textureSize + patchSize * lump.readShort(position + countOffset))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importPatchNames(PersistenceElement &in, long length,
                                                           ArrayList<String> *outNames, String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomTextureDefinitionPersistence", "java.lang.String", "patch names",
                             &problem);
    const long count = lump.readInt(0);
    long i;

    if (count < 0 || 4 + 8L * count > lump.size())
    {
        lump.fail("the count of patch names is not valid");
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return FALSE;
    }

    ArrayList<String> names;
    for (i = 0; i < count; i++)
    {
        names.add(lump.readName(4 + 8 * i));
    }
    *outNames = names;
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importTextureDefinitions(PersistenceElement &in, long length,
                                                                   const ArrayList<String> &patchNames,
                                                                   ArrayList<DoomTextureDefinition> *outTextures,
                                                                   String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomTextureDefinitionPersistence",
                             "vsdk.toolkit.media.doom.DoomTextureDefinition", "textures", &problem);
    const long count = lump.readInt(0);
    long i;
    long p;

    if (count < 0 || 4 + 4L * count > lump.size())
    {
        lump.fail("the count of textures is not valid");
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return FALSE;
    }

    const BOOLEAN strife = !hasSizes(lump, count, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE, 20) &&
                           hasSizes(lump, count, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE, 16);
    const long textureSize = strife ? (long)STRIFE_TEXTURE_SIZE : (long)DOOM_TEXTURE_SIZE;
    const long patchSize = strife ? (long)STRIFE_PATCH_SIZE : (long)DOOM_PATCH_SIZE;

    ArrayList<DoomTextureDefinition> textures;
    for (i = 0; i < count; i++)
    {
        const long position = lump.readInt(4 + 4 * i);
        const long patchCount = lump.readShort(position + textureSize - 2);
        ArrayList<DoomPatchPlacement> patches;

        for (p = 0; p < patchCount && !lump.hasFailed(); p++)
        {
            const long record = position + textureSize + patchSize * p;
            const long patch = lump.readShort(record + 4);

            if (patch < 0 || patch >= patchNames.size())
            {
                lump.fail("a texture refers to a patch that PNAMES has not");
            }
            if (lump.hasFailed())
            {
                break;
            }
            const long originX = lump.readShort(record);
            const long originY = lump.readShort(record + 2);
            patches.add(DoomPatchPlacement(patchNames.get(patch), originX, originY));
        }

        const String name = lump.readName(position);
        const long width = lump.readShort(position + 12);
        const long height = lump.readShort(position + 14);
        if (lump.hasFailed())
        {
            *outProblem = problem;
            return FALSE;
        }
        textures.add(DoomTextureDefinition(name, width, height, patches));
    }
    *outTextures = textures;
    return TRUE;
}
