#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"

#include "vsdk/toolkit/io/PersistenceElement.h"

const char *const DoomTextureDefinitionPersistence::PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
const char *const DoomTextureDefinitionPersistence::NAMES_TYPE = "java.lang.String[]";
const char *const DoomTextureDefinitionPersistence::TEXTURES_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
const char *const DoomTextureDefinitionPersistence::TEXTURE_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition";
const char *const DoomTextureDefinitionPersistence::OFFSETS_TYPE = "textureOffsets";
const char *const DoomTextureDefinitionPersistence::PLACEMENTS_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement[]";
const char *const DoomTextureDefinitionPersistence::PLACEMENT_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement";
const char *const DoomTextureDefinitionPersistence::PATCH_INDEX_TYPE = "patchIndex";

BOOLEAN DoomTextureDefinitionPersistence::hasSizes(const ArrayList<long> &ends, long firstOffset, long textureSize,
                                                   long patchSize)
{
    long offset = firstOffset;
    long i;

    for (i = 0; i < ends.size(); i++)
    {
        const long patchesSize = ends.get(i) - offset - textureSize;

        if (patchesSize < 0 || patchesSize % patchSize != 0)
        {
            return FALSE;
        }
        offset = ends.get(i);
    }
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::isStrife(const ArrayList<long> &offsets, long length)
{
    ArrayList<long> ends;
    long i;

    if (offsets.isEmpty())
    {
        return FALSE;
    }
    for (i = 0; i < offsets.size(); i++)
    {
        if (offsets.get(i) < 0 || offsets.get(i) > length)
        {
            return FALSE;
        }
        if (i > 0)
        {
            ends.add(offsets.get(i));
        }
    }
    const long first = offsets.get(0);
    if (!hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE))
    {
        return FALSE;
    }
    if (!hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE))
    {
        return TRUE;
    }
    // Both ones fit between the offsets: the end of the last texture, when nothing follows it, tells them apart
    ends.add(length);
    return hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE) &&
           !hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE);
}

BOOLEAN DoomTextureDefinitionPersistence::fail(const char *message, String *outProblem)
{
    *outProblem = "DoomTextureDefinitionPersistence: ";
    *outProblem += message;
    return FALSE;
}

BOOLEAN DoomTextureDefinitionPersistence::check(int status, String *outProblem)
{
    return status == PERSISTENCE_OK || fail("can not read the lump", outProblem);
}

BOOLEAN DoomTextureDefinitionPersistence::importPatchNames(PersistenceElement &in, long length,
                                                           DoomPatchNames *outNames, String *outProblem)
{
    PersistenceLabel *label;
    BOOLEAN imported;

    if (length < COUNT_SIZE)
    {
        return fail("the lump has no count of patch names", outProblem);
    }
    label = in.startLabel(PATCH_NAMES_TYPE, "patchNames");
    imported = importPatchNamesFields(in, length, outNames, outProblem);
    // It also ends the labels started inside it
    in.endLabel(label);
    return imported;
}

BOOLEAN DoomTextureDefinitionPersistence::importPatchNamesFields(PersistenceElement &in, long length,
                                                                 DoomPatchNames *outNames, String *outProblem)
{
    DoomPatchNames patchNames;
    PersistenceLabel *namesLabel;
    unsigned long patchCount = 0;
    unsigned long i;

    if (!check(in.readUInt32LE(&patchCount), outProblem))
    {
        return FALSE;
    }
    if (patchCount > (unsigned long)((length - COUNT_SIZE) / DoomPatchNames::NAME_SIZE))
    {
        return fail("the count of patch names is not valid", outProblem);
    }
    namesLabel = in.startLabel(NAMES_TYPE, "names");
    for (i = 0; i < patchCount; i++)
    {
        String patchName;

        if (!check(in.readFixedSizeAsciiString(DoomPatchNames::NAME_SIZE, &patchName), outProblem))
        {
            return FALSE;
        }
        patchNames.add(patchName);
    }
    in.endLabel(namesLabel);
    *outNames = patchNames;
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importTextureDefinitions(PersistenceElement &in, long length,
                                                                   const DoomPatchNames &patchNames,
                                                                   ArrayList<DoomTextureDefinition> *outTextures,
                                                                   String *outProblem)
{
    PersistenceLabel *label;
    BOOLEAN imported;
    long start = 0;

    if (length < COUNT_SIZE)
    {
        return fail("the lump has no count of textures", outProblem);
    }
    if (!check(in.position(&start), outProblem))
    {
        return FALSE;
    }
    label = in.startLabel(TEXTURES_TYPE, "textureDefinitions");
    imported = importTextureDefinitionsFields(in, start, length, patchNames, outTextures, outProblem);
    // It also ends the labels started inside it
    in.endLabel(label);
    return imported;
}

BOOLEAN DoomTextureDefinitionPersistence::importTextureDefinitionsFields(PersistenceElement &in, long start,
                                                                         long length,
                                                                         const DoomPatchNames &patchNames,
                                                                         ArrayList<DoomTextureDefinition> *outTextures,
                                                                         String *outProblem)
{
    ArrayList<long> offsets;
    PersistenceLabel *offsetsLabel;
    long textureCount = 0;
    long i;

    if (!check(in.readInt32LE(&textureCount), outProblem))
    {
        return FALSE;
    }
    if (textureCount < 0 || textureCount > (length - COUNT_SIZE) / OFFSET_SIZE)
    {
        return fail("the count of textures is not valid", outProblem);
    }
    offsetsLabel = in.startLabel(OFFSETS_TYPE, "offsets");
    for (i = 0; i < textureCount; i++)
    {
        long offset = 0;

        if (!check(in.readInt32LE(&offset), outProblem))
        {
            return FALSE;
        }
        offsets.add(offset);
    }
    in.endLabel(offsetsLabel);
    return importTextures(in, start, length, offsets, patchNames, outTextures, outProblem);
}

BOOLEAN DoomTextureDefinitionPersistence::importTextures(PersistenceElement &in, long start, long length,
                                                         const ArrayList<long> &offsets,
                                                         const DoomPatchNames &patchNames,
                                                         ArrayList<DoomTextureDefinition> *outTextures,
                                                         String *outProblem)
{
    const BOOLEAN strife = isStrife(offsets, length);
    const long textureSize = strife ? (long)STRIFE_TEXTURE_SIZE : (long)DOOM_TEXTURE_SIZE;
    ArrayList<DoomTextureDefinition> textures;
    PersistenceLabel *texturesLabel = in.startLabel(TEXTURES_TYPE, "textures");
    long i;

    for (i = 0; i < offsets.size(); i++)
    {
        const long offset = offsets.get(i);
        PersistenceLabel *textureLabel;
        DoomTextureDefinition texture;
        long position = 0;

        if (offset < 0 || offset > length - textureSize)
        {
            return fail("a texture is out of the lump", outProblem);
        }
        if (!check(in.position(&position), outProblem) ||
            (position != start + offset && !check(in.seek(start + offset), outProblem)))
        {
            return FALSE;
        }
        textureLabel = in.startLabel(TEXTURE_TYPE, "texture");
        if (!importTexture(in, length - offset - textureSize, strife, patchNames, &texture, outProblem))
        {
            return FALSE;
        }
        textures.add(texture);
        in.endLabel(textureLabel);
    }
    in.endLabel(texturesLabel);
    *outTextures = textures;
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importTexture(PersistenceElement &in, long room, BOOLEAN strife,
                                                        const DoomPatchNames &patchNames,
                                                        DoomTextureDefinition *outTexture, String *outProblem)
{
    ArrayList<DoomPatchPlacement> patches;
    String name;
    // masked and columnDirectory, which nothing uses
    long unused = 0;
    int width = 0;
    int height = 0;
    int patchCount = 0;

    if (!check(in.readFixedSizeAsciiString(TEXTURE_NAME_SIZE, &name), outProblem) ||
        !check(in.readInt32LE(&unused), outProblem) || !check(in.readInt16LE(&width), outProblem) ||
        !check(in.readInt16LE(&height), outProblem) || (!strife && !check(in.readInt32LE(&unused), outProblem)) ||
        !check(in.readInt16LE(&patchCount), outProblem))
    {
        return FALSE;
    }
    if (patchCount > room / (strife ? (long)STRIFE_PATCH_SIZE : (long)DOOM_PATCH_SIZE))
    {
        return fail("a texture has patches out of the lump", outProblem);
    }
    if (!importPlacements(in, patchCount, strife, patchNames, &patches, outProblem))
    {
        return FALSE;
    }
    *outTexture = DoomTextureDefinition(name, width, height, patches);
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importPlacements(PersistenceElement &in, int patchCount, BOOLEAN strife,
                                                           const DoomPatchNames &patchNames,
                                                           ArrayList<DoomPatchPlacement> *outPatches,
                                                           String *outProblem)
{
    PersistenceLabel *patchesLabel = in.startLabel(PLACEMENTS_TYPE, "patches");
    int i;

    for (i = 0; i < patchCount; i++)
    {
        PersistenceLabel *patchLabel = in.startLabel(PLACEMENT_TYPE, "patch");
        DoomPatchPlacement patch;

        if (!importPlacement(in, patchLabel, strife, patchNames, &patch, outProblem))
        {
            return FALSE;
        }
        outPatches->add(patch);
        in.endLabel(patchLabel);
    }
    in.endLabel(patchesLabel);
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importPlacement(PersistenceElement &in, PersistenceLabel *patchLabel,
                                                          BOOLEAN strife, const DoomPatchNames &patchNames,
                                                          DoomPatchPlacement *outPatch, String *outProblem)
{
    PersistenceLabel *indexLabel;
    // stepDirection and colorMap, which nothing uses
    int unused = 0;
    int originX = 0;
    int originY = 0;
    int patchIndex = 0;

    if (!check(in.readInt16LE(&originX), outProblem) || !check(in.readInt16LE(&originY), outProblem))
    {
        return FALSE;
    }
    indexLabel = in.startLabel(PATCH_INDEX_TYPE, "patchIndex");
    if (!check(in.readInt16LE(&patchIndex), outProblem))
    {
        return FALSE;
    }
    if (patchIndex < 0 || patchIndex >= patchNames.getCount())
    {
        return fail("a texture refers to a patch that PNAMES has not", outProblem);
    }
    const String &name = patchNames.getName(patchIndex);
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String text = String::valueOf((long)patchIndex);
    text += ": ";
    text += name;
    indexLabel->setText(text);
    in.endLabel(indexLabel);
    if (!strife && (!check(in.readInt16LE(&unused), outProblem) || !check(in.readInt16LE(&unused), outProblem)))
    {
        return FALSE;
    }
    text = name;
    text += " at (";
    text += String::valueOf((long)originX);
    text += ", ";
    text += String::valueOf((long)originY);
    text += ")";
    patchLabel->setText(text);
    *outPatch = DoomPatchPlacement(name, originX, originY, patchIndex);
    return TRUE;
}
