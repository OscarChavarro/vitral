#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"

BOOLEAN DoomTextureCompositionPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory,
                                                    const String &name, long *outSize, String *outProblem)
{
    const long lump = directory.findLump(name);

    if (lump < 0)
    {
        *outProblem = "DoomTextureCompositionPersistence: the WAD has no lump ";
        *outProblem += name;
        return FALSE;
    }
    if (wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK)
    {
        *outProblem = "DoomTextureCompositionPersistence: can not seek the lump ";
        *outProblem += name;
        return FALSE;
    }
    *outSize = directory.getLump(lump).getSize();
    return TRUE;
}

DoomTextureComposition *DoomTextureCompositionPersistence::importComposition(PersistenceElement &wad,
                                                                             const WadDirectory &directory,
                                                                             const String &lump, long texture,
                                                                             String *outProblem)
{
    DoomPatchNames patchNames;
    ArrayList<DoomTextureDefinition> definitions;
    ArrayList<DoomPicture> pictures;
    long size = 0;
    long p;

    if (!seekLump(wad, directory, "PNAMES", &size, outProblem) ||
        !DoomTextureDefinitionPersistence::importPatchNames(wad, size, &patchNames, outProblem) ||
        !seekLump(wad, directory, lump, &size, outProblem) ||
        !DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames, &definitions, outProblem))
    {
        return NULL;
    }
    if (texture < 0 || texture >= definitions.size())
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomTextureCompositionPersistence: ";
        *outProblem += lump;
        *outProblem += " has no texture ";
        *outProblem += String::valueOf(texture);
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
            if (!seekLump(wad, directory, name, &size, outProblem) ||
                !DoomPicturePersistence::importPicture(wad, size, &picture, outProblem))
            {
                return NULL;
            }
        }
        pictures.add(picture);
    }
    return new DoomTextureComposition(lump, texture, definition, pictures);
}
