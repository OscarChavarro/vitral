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

BOOLEAN DoomTextureDefinitionPersistence::fail(const char *messageRef, String *outProblemRef)
{
    *outProblemRef = "DoomTextureDefinitionPersistence: ";
    *outProblemRef += messageRef;
    return FALSE;
}

BOOLEAN DoomTextureDefinitionPersistence::check(int status, String *outProblemRef)
{
    return status == PERSISTENCE_OK || fail("can not read the lump", outProblemRef);
}

BOOLEAN DoomTextureDefinitionPersistence::importPatchNames(PersistenceElement &in, long length,
                                                           DoomPatchNames *outNamesRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    BOOLEAN imported;

    if (length < COUNT_SIZE)
    {
        return fail("the lump has no count of patch names", outProblemRef);
    }
    labelRef = in.startLabel(PATCH_NAMES_TYPE, "patchNames");
    imported = importPatchNamesFields(in, length, outNamesRef, outProblemRef);
    // It also ends the labels started inside it
    in.endLabel(labelRef);
    return imported;
}

BOOLEAN DoomTextureDefinitionPersistence::importPatchNamesFields(PersistenceElement &in, long length,
                                                                 DoomPatchNames *outNamesRef, String *outProblemRef)
{
    DoomPatchNames patchNames;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *namesLabelRef;
    unsigned long patchCount = 0;
    unsigned long i;

    if (!check(in.readUInt32LE(&patchCount), outProblemRef))
    {
        return FALSE;
    }
    if (patchCount > (unsigned long)((length - COUNT_SIZE) / DoomPatchNames::NAME_SIZE))
    {
        return fail("the count of patch names is not valid", outProblemRef);
    }
    namesLabelRef = in.startLabel(NAMES_TYPE, "names");
    for (i = 0; i < patchCount; i++)
    {
        String patchName;

        if (!check(in.readFixedSizeAsciiString(DoomPatchNames::NAME_SIZE, &patchName), outProblemRef))
        {
            return FALSE;
        }
        patchNames.add(patchName);
    }
    in.endLabel(namesLabelRef);
    *outNamesRef = patchNames;
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importTextureDefinitions(PersistenceElement &in, long length,
                                                                   const DoomPatchNames &patchNames,
                                                                   ArrayList<DoomTextureDefinition> *outTexturesRef,
                                                                   String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    BOOLEAN imported;
    long start = 0;

    if (length < COUNT_SIZE)
    {
        return fail("the lump has no count of textures", outProblemRef);
    }
    if (!check(in.position(&start), outProblemRef))
    {
        return FALSE;
    }
    labelRef = in.startLabel(TEXTURES_TYPE, "textureDefinitions");
    imported = importTextureDefinitionsFields(in, start, length, patchNames, outTexturesRef, outProblemRef);
    // It also ends the labels started inside it
    in.endLabel(labelRef);
    return imported;
}

BOOLEAN DoomTextureDefinitionPersistence::importTextureDefinitionsFields(PersistenceElement &in, long start,
                                                                         long length,
                                                                         const DoomPatchNames &patchNames,
                                                                         ArrayList<DoomTextureDefinition> *outTexturesRef,
                                                                         String *outProblemRef)
{
    ArrayList<long> offsets;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *offsetsLabelRef;
    long textureCount = 0;
    long i;

    if (!check(in.readInt32LE(&textureCount), outProblemRef))
    {
        return FALSE;
    }
    if (textureCount < 0 || textureCount > (length - COUNT_SIZE) / OFFSET_SIZE)
    {
        return fail("the count of textures is not valid", outProblemRef);
    }
    offsetsLabelRef = in.startLabel(OFFSETS_TYPE, "offsets");
    for (i = 0; i < textureCount; i++)
    {
        long offset = 0;

        if (!check(in.readInt32LE(&offset), outProblemRef))
        {
            return FALSE;
        }
        offsets.add(offset);
    }
    in.endLabel(offsetsLabelRef);
    return importTextures(in, start, length, offsets, patchNames, outTexturesRef, outProblemRef);
}

BOOLEAN DoomTextureDefinitionPersistence::importTextures(PersistenceElement &in, long start, long length,
                                                         const ArrayList<long> &offsets,
                                                         const DoomPatchNames &patchNames,
                                                         ArrayList<DoomTextureDefinition> *outTexturesRef,
                                                         String *outProblemRef)
{
    const BOOLEAN strife = isStrife(offsets, length);
    const long textureSize = strife ? (long)STRIFE_TEXTURE_SIZE : (long)DOOM_TEXTURE_SIZE;
    ArrayList<DoomTextureDefinition> textures;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *texturesLabelRef = in.startLabel(TEXTURES_TYPE, "textures");
    long i;

    for (i = 0; i < offsets.size(); i++)
    {
        const long offset = offsets.get(i);
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
        /// deleted here.
        PersistenceLabel *textureLabelRef;
        DoomTextureDefinition texture;
        long position = 0;

        if (offset < 0 || offset > length - textureSize)
        {
            return fail("a texture is out of the lump", outProblemRef);
        }
        if (!check(in.position(&position), outProblemRef) ||
            (position != start + offset && !check(in.seek(start + offset), outProblemRef)))
        {
            return FALSE;
        }
        textureLabelRef = in.startLabel(TEXTURE_TYPE, "texture");
        if (!importTexture(in, length - offset - textureSize, strife, patchNames, &texture, outProblemRef))
        {
            return FALSE;
        }
        textures.add(texture);
        in.endLabel(textureLabelRef);
    }
    in.endLabel(texturesLabelRef);
    *outTexturesRef = textures;
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importTexture(PersistenceElement &in, long room, BOOLEAN strife,
                                                        const DoomPatchNames &patchNames,
                                                        DoomTextureDefinition *outTextureRef, String *outProblemRef)
{
    ArrayList<DoomPatchPlacement> patches;
    String name;
    // masked and columnDirectory, which nothing uses
    long unused = 0;
    int width = 0;
    int height = 0;
    int patchCount = 0;

    if (!check(in.readFixedSizeAsciiString(TEXTURE_NAME_SIZE, &name), outProblemRef) ||
        !check(in.readInt32LE(&unused), outProblemRef) || !check(in.readInt16LE(&width), outProblemRef) ||
        !check(in.readInt16LE(&height), outProblemRef) || (!strife && !check(in.readInt32LE(&unused), outProblemRef)) ||
        !check(in.readInt16LE(&patchCount), outProblemRef))
    {
        return FALSE;
    }
    if (patchCount > room / (strife ? (long)STRIFE_PATCH_SIZE : (long)DOOM_PATCH_SIZE))
    {
        return fail("a texture has patches out of the lump", outProblemRef);
    }
    if (!importPlacements(in, patchCount, strife, patchNames, &patches, outProblemRef))
    {
        return FALSE;
    }
    *outTextureRef = DoomTextureDefinition(name, width, height, patches);
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importPlacements(PersistenceElement &in, int patchCount, BOOLEAN strife,
                                                           const DoomPatchNames &patchNames,
                                                           ArrayList<DoomPatchPlacement> *outPatchesRef,
                                                           String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *patchesLabelRef = in.startLabel(PLACEMENTS_TYPE, "patches");
    int i;

    for (i = 0; i < patchCount; i++)
    {
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
        /// deleted here.
        PersistenceLabel *patchLabelRef = in.startLabel(PLACEMENT_TYPE, "patch");
        DoomPatchPlacement patch;

        if (!importPlacement(in, patchLabelRef, strife, patchNames, &patch, outProblemRef))
        {
            return FALSE;
        }
        outPatchesRef->add(patch);
        in.endLabel(patchLabelRef);
    }
    in.endLabel(patchesLabelRef);
    return TRUE;
}

BOOLEAN DoomTextureDefinitionPersistence::importPlacement(PersistenceElement &in, PersistenceLabel *patchLabelRef,
                                                          BOOLEAN strife, const DoomPatchNames &patchNames,
                                                          DoomPatchPlacement *outPatchRef, String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *indexLabelRef;
    // stepDirection and colorMap, which nothing uses
    int unused = 0;
    int originX = 0;
    int originY = 0;
    int patchIndex = 0;

    if (!check(in.readInt16LE(&originX), outProblemRef) || !check(in.readInt16LE(&originY), outProblemRef))
    {
        return FALSE;
    }
    indexLabelRef = in.startLabel(PATCH_INDEX_TYPE, "patchIndex");
    if (!check(in.readInt16LE(&patchIndex), outProblemRef))
    {
        return FALSE;
    }
    if (patchIndex < 0 || patchIndex >= patchNames.getCount())
    {
        return fail("a texture refers to a patch that PNAMES has not", outProblemRef);
    }
    const String &name = patchNames.getName(patchIndex);
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String text = String::valueOf((long)patchIndex);
    text += ": ";
    text += name;
    indexLabelRef->setText(text);
    in.endLabel(indexLabelRef);
    if (!strife && (!check(in.readInt16LE(&unused), outProblemRef) || !check(in.readInt16LE(&unused), outProblemRef)))
    {
        return FALSE;
    }
    text = name;
    text += " at (";
    text += String::valueOf((long)originX);
    text += ", ";
    text += String::valueOf((long)originY);
    text += ")";
    patchLabelRef->setText(text);
    *outPatchRef = DoomPatchPlacement(name, originX, originY, patchIndex);
    return TRUE;
}
