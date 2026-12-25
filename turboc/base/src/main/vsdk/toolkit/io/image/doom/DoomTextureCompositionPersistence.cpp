#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"

BOOLEAN DoomTextureCompositionPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory,
                                                    const String &name, long *outSizeRef, String *outProblemRef)
{
    const long lump = directory.findLump(name);

    if (lump < 0)
    {
        *outProblemRef = "DoomTextureCompositionPersistence: the WAD has no lump ";
        *outProblemRef += name;
        return FALSE;
    }
    if (wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK)
    {
        *outProblemRef = "DoomTextureCompositionPersistence: can not seek the lump ";
        *outProblemRef += name;
        return FALSE;
    }
    *outSizeRef = directory.getLump(lump).getSize();
    return TRUE;
}

DoomTextureComposition *DoomTextureCompositionPersistence::importComposition(PersistenceElement &wad,
                                                                             const WadDirectory &directory,
                                                                             const String &lump, long texture,
                                                                             String *outProblemRef)
{
    DoomPatchNames patchNames;
    ArrayList<DoomTextureDefinition> definitions;
    ArrayList<DoomPicture> pictures;
    long size = 0;
    long p;

    if (!seekLump(wad, directory, "PNAMES", &size, outProblemRef) ||
        !DoomTextureDefinitionPersistence::importPatchNames(wad, size, &patchNames, outProblemRef) ||
        !seekLump(wad, directory, lump, &size, outProblemRef) ||
        !DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames, &definitions, outProblemRef))
    {
        return NULL;
    }
    if (texture < 0 || texture >= definitions.size())
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomTextureCompositionPersistence: ";
        *outProblemRef += lump;
        *outProblemRef += " has no texture ";
        *outProblemRef += String::valueOf(texture);
        return NULL;
    }
    const DoomTextureDefinition &definition = definitions.get(texture);
    for (p = 0; p < definition.getPatches().size(); p++)
    {
        const String &name = definition.getPatches().get(p).getPatchName();
        DoomPicture picture;
        long read = 0;

        while (read < p && !definition.getPatches().get(read).getPatchName().equalsIgnoreCase(name))
        {
            read++;
        }
        if (read < p)
        {
            picture = pictures.get(read);
        }
        else if (directory.findLump(name) >= 0)
        {
            if (!seekLump(wad, directory, name, &size, outProblemRef) ||
                !DoomPicturePersistence::importPicture(wad, size, &picture, outProblemRef))
            {
                return NULL;
            }
        }
        pictures.add(picture);
    }
    return new DoomTextureComposition(lump, texture, definition, pictures);
}
