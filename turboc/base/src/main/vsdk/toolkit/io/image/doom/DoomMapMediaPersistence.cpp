#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"

BOOLEAN DoomMapMediaPersistence::seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblem)
{
    if (wad.seek(lump.getPosition()) != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomMapMediaPersistence: can not seek the lump ";
        *outProblem += lump.getName();
        return FALSE;
    }
    return TRUE;
}

void DoomMapMediaPersistence::addName(ArrayList<String> &names, const String &name)
{
    long i;

    if (name.isEmpty() || name.equals("-"))
    {
        return;
    }
    for (i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return;
        }
    }
    names.add(name);
}

BOOLEAN DoomMapMediaPersistence::importDefinitions(PersistenceElement &wad, const WadDirectory &directory,
                                                   ArrayList<DoomTextureDefinition> *outDefinitions,
                                                   String *outProblem)
{
    ArrayList<DoomTextureDefinition> definitions;
    DoomPatchNames patchNames;
    const long pnames = directory.findLump("PNAMES");
    const char *const lumps[] = { "TEXTURE1", "TEXTURE2" };
    long l;
    long i;

    if (pnames < 0)
    {
        *outDefinitions = definitions;
        return TRUE;
    }
    if (!seekLump(wad, directory.getLump(pnames), outProblem) ||
        !DoomTextureDefinitionPersistence::importPatchNames(wad, directory.getLump(pnames).getSize(), &patchNames,
                                                            outProblem))
    {
        return FALSE;
    }
    for (l = 0; l < 2; l++)
    {
        const long index = directory.findLump(lumps[l]);
        ArrayList<DoomTextureDefinition> some;

        if (index < 0)
        {
            continue;
        }
        if (!seekLump(wad, directory.getLump(index), outProblem) ||
            !DoomTextureDefinitionPersistence::importTextureDefinitions(wad, directory.getLump(index).getSize(),
                                                                        patchNames, &some, outProblem))
        {
            return FALSE;
        }
        for (i = 0; i < some.size(); i++)
        {
            definitions.add(some.get(i));
        }
    }
    *outDefinitions = definitions;
    return TRUE;
}

BOOLEAN DoomMapMediaPersistence::importTexture(PersistenceElement &wad, const WadDirectory &directory,
                                               const ArrayList<DoomTextureDefinition> &definitions,
                                               const String &name, DoomPicture *outTexture, String *outProblem)
{
    long i;
    long p;

    for (i = 0; i < definitions.size(); i++)
    {
        const DoomTextureDefinition &definition = definitions.get(i);

        if (!definition.getName().equalsIgnoreCase(name))
        {
            continue;
        }
        ArrayList<DoomPicture> pictures;
        for (p = 0; p < definition.getPatches().size(); p++)
        {
            const long lump = directory.findLump(definition.getPatches().get(p).getPatchName());
            DoomPicture picture;

            if (lump >= 0)
            {
                if (!seekLump(wad, directory.getLump(lump), outProblem) ||
                    !DoomPicturePersistence::importPicture(wad, directory.getLump(lump).getSize(), &picture,
                                                           outProblem))
                {
                    return FALSE;
                }
            }
            pictures.add(picture);
        }
        *outTexture = definition.compose(pictures);
        return TRUE;
    }
    *outTexture = DoomPicture();
    return TRUE;
}

long DoomMapMediaPersistence::findFlat(const WadDirectory &directory, const String &name)
{
    long found = -1;
    BOOLEAN inside = FALSE;
    long i;

    for (i = 0; i < directory.getLumpCount(); i++)
    {
        const String &lumpName = directory.getLump(i).getName();

        if (lumpName.equalsIgnoreCase("F_START") || lumpName.equalsIgnoreCase("FF_START"))
        {
            inside = TRUE;
        }
        else if (lumpName.equalsIgnoreCase("F_END") || lumpName.equalsIgnoreCase("FF_END"))
        {
            inside = FALSE;
        }
        else if (inside && lumpName.equalsIgnoreCase(name))
        {
            found = i;
        }
    }
    return found;
}

void DoomMapMediaPersistence::addAnimation(ArrayList<DoomPictureAnimation> &animations, BOOLEAN flat,
                                           const ArrayList<String> &namesOfTheWad, long first, long last,
                                           ArrayList<String> &namesOfTheMap)
{
    long i;
    BOOLEAN shown = FALSE;
    ArrayList<String> frames;

    if (first < 0 || last <= first)
    {
        return;
    }
    for (i = first; i <= last; i++)
    {
        frames.add(namesOfTheWad.get(i));
    }
    const DoomPictureAnimation animation(flat, frames, DoomPictureAnimationRange::TICS_PER_FRAME);
    for (i = 0; i < namesOfTheMap.size() && !shown; i++)
    {
        shown = animation.indexOf(namesOfTheMap.get(i)) >= 0;
    }
    if (!shown)
    {
        return;
    }
    animations.add(animation);
    for (i = 0; i < frames.size(); i++)
    {
        addName(namesOfTheMap, frames.get(i));
    }
}

long DoomMapMediaPersistence::findDefinition(const ArrayList<DoomTextureDefinition> &definitions,
                                             const String &name)
{
    long i;

    for (i = 0; i < definitions.size(); i++)
    {
        if (definitions.get(i).getName().equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}

void DoomMapMediaPersistence::addTextureAnimations(ArrayList<DoomPictureAnimation> &animations,
                                                   const ArrayList<DoomTextureDefinition> &definitions,
                                                   ArrayList<String> &textureNames)
{
    long i;
    ArrayList<String> names;

    for (i = 0; i < definitions.size(); i++)
    {
        names.add(definitions.get(i).getName().toUpperCase());
    }
    for (i = 0; i < DoomPictureAnimationRange::COUNT; i++)
    {
        const DoomPictureAnimationRange range((DoomPictureAnimationRange::Value)i);

        if (!range.isFlat())
        {
            addAnimation(animations, FALSE, names, findDefinition(definitions, range.getFirstName()),
                         findDefinition(definitions, range.getLastName()), textureNames);
        }
    }
}

void DoomMapMediaPersistence::addFlatAnimations(ArrayList<DoomPictureAnimation> &animations,
                                                const WadDirectory &directory, ArrayList<String> &flatNames)
{
    long i;
    ArrayList<String> names;

    for (i = 0; i < directory.getLumpCount(); i++)
    {
        names.add(directory.getLump(i).getName());
    }
    for (i = 0; i < DoomPictureAnimationRange::COUNT; i++)
    {
        const DoomPictureAnimationRange range((DoomPictureAnimationRange::Value)i);

        if (range.isFlat())
        {
            addAnimation(animations, TRUE, names, findFlat(directory, range.getFirstName()),
                         findFlat(directory, range.getLastName()), flatNames);
        }
    }
}

DoomMapMedia *DoomMapMediaPersistence::importMedia(PersistenceElement &wad, const WadDirectory &directory,
                                                   const DoomMap &map, String *outProblem)
{
    ArrayList<String> none;

    return importMedia(wad, directory, map, none, outProblem);
}

/**
C++ port note: the palette is deleted when a later lump fails, as the
`catch (...)` of the cpp port does
*/
DoomMapMedia *DoomMapMediaPersistence::importMedia(PersistenceElement &wad, const WadDirectory &directory,
                                                   const DoomMap &map,
                                                   const ArrayList<String> &otherTextureNames, String *outProblem)
{
    const long playpal = directory.findLump("PLAYPAL");
    RGBColorPalette *palette;
    long i;

    if (playpal < 0)
    {
        *outProblem = "DoomMapMediaPersistence: the WAD has no PLAYPAL";
        return NULL;
    }
    if (!seekLump(wad, directory.getLump(playpal), outProblem))
    {
        return NULL;
    }
    palette = DoomPalettePersistence::importPalette(wad, directory.getLump(playpal).getSize(), outProblem);
    if (palette == NULL)
    {
        return NULL;
    }

    ArrayList<String> textureNames;
    for (i = 0; i < map.getLineSides().size(); i++)
    {
        const DoomLineSide &side = map.getLineSides().get(i);

        addName(textureNames, side.getUpperTexture());
        addName(textureNames, side.getMiddleTexture());
        addName(textureNames, side.getLowerTexture());
    }
    for (i = 0; i < otherTextureNames.size(); i++)
    {
        addName(textureNames, otherTextureNames.get(i));
    }

    ArrayList<DoomTextureDefinition> definitions;
    if (!importDefinitions(wad, directory, &definitions, outProblem))
    {
        delete palette;
        return NULL;
    }

    ArrayList<DoomPictureAnimation> animations;
    addTextureAnimations(animations, definitions, textureNames);

    ArrayList<DoomPicture> textures;
    for (i = 0; i < textureNames.size(); i++)
    {
        DoomPicture texture;

        if (!importTexture(wad, directory, definitions, textureNames.get(i), &texture, outProblem))
        {
            delete palette;
            return NULL;
        }
        textures.add(texture);
    }

    ArrayList<String> flatNames;
    for (i = 0; i < map.getSectors().size(); i++)
    {
        addName(flatNames, map.getSectors().get(i).getFloorFlat());
        addName(flatNames, map.getSectors().get(i).getCeilingFlat());
    }
    ArrayList<String> drawnFlatNames;
    for (i = 0; i < flatNames.size(); i++)
    {
        if (!flatNames.get(i).equalsIgnoreCase(map.getSkyBackground().getFlat()))
        {
            drawnFlatNames.add(flatNames.get(i));
        }
    }
    flatNames = drawnFlatNames;
    addFlatAnimations(animations, directory, flatNames);

    ArrayList<DoomPicture> flats;
    for (i = 0; i < flatNames.size(); i++)
    {
        const long lump = findFlat(directory, flatNames.get(i));
        DoomPicture flat;

        if (lump >= 0)
        {
            if (!seekLump(wad, directory.getLump(lump), outProblem) ||
                !DoomPicturePersistence::importFlat(wad, directory.getLump(lump).getSize(), &flat, outProblem))
            {
                delete palette;
                return NULL;
            }
        }
        flats.add(flat);
    }

    DoomPicture sky;
    if (!importTexture(wad, directory, definitions, map.getSkyBackground().getTexture(), &sky, outProblem))
    {
        delete palette;
        return NULL;
    }
    return new DoomMapMedia(palette, textureNames, textures, flatNames, flats, sky, animations);
}
