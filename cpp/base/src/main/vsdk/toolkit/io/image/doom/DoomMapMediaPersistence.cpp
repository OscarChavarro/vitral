#include "java/io/IOException.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

void DoomMapMediaPersistence::seekLump(PersistenceElement &wad, const WadLump &lump)
{
    if (wad.seek(lump.getPosition()) != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomMapMediaPersistence: can not seek the lump ") + lump.getName());
    }
}

void DoomMapMediaPersistence::addName(java::ArrayList<java::String> &names, const java::String &name)
{
    if (name.isEmpty() || name.equals("-"))
    {
        return;
    }
    for (int i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return;
        }
    }
    names.add(name);
}

java::ArrayList<DoomTextureDefinition> DoomMapMediaPersistence::importDefinitions(PersistenceElement &wad,
                                                                                  const WadDirectory &directory)
{
    java::ArrayList<DoomTextureDefinition> definitions;
    const int pnames = directory.findLump("PNAMES");
    if (pnames < 0)
    {
        return definitions;
    }
    seekLump(wad, directory.getLump(pnames));
    const java::ArrayList<java::String> patchNames =
        DoomTextureDefinitionPersistence::importPatchNames(wad, directory.getLump(pnames).getSize());
    const char *const lumps[] = { "TEXTURE1", "TEXTURE2" };
    for (int l = 0; l < 2; l++)
    {
        const int index = directory.findLump(lumps[l]);
        if (index < 0)
        {
            continue;
        }
        seekLump(wad, directory.getLump(index));
        const java::ArrayList<DoomTextureDefinition> some =
            DoomTextureDefinitionPersistence::importTextureDefinitions(wad, directory.getLump(index).getSize(),
                                                                       patchNames);
        for (int i = 0; i < some.size(); i++)
        {
            definitions.add(some.get(i));
        }
    }
    return definitions;
}

DoomPicture DoomMapMediaPersistence::importTexture(PersistenceElement &wad, const WadDirectory &directory,
                                                   const java::ArrayList<DoomTextureDefinition> &definitions,
                                                   const java::String &name)
{
    for (int i = 0; i < definitions.size(); i++)
    {
        const DoomTextureDefinition &definition = definitions.get(i);
        if (!definition.getName().equalsIgnoreCase(name))
        {
            continue;
        }
        java::ArrayList<DoomPicture> pictures;
        for (int p = 0; p < definition.getPatches().size(); p++)
        {
            const int lump = directory.findLump(definition.getPatches().get(p).getPatchName());
            if (lump < 0)
            {
                pictures.add(DoomPicture());
                continue;
            }
            seekLump(wad, directory.getLump(lump));
            pictures.add(DoomPicturePersistence::importPicture(wad, directory.getLump(lump).getSize()));
        }
        return definition.compose(pictures);
    }
    return DoomPicture();
}

java::HashMap<java::String, int> DoomMapMediaPersistence::indexFlats(const WadDirectory &directory)
{
    java::HashMap<java::String, int> flats;
    bool inside = false;
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const java::String &lumpName = directory.getLump(i).getName();
        if (lumpName.equalsIgnoreCase("F_START") || lumpName.equalsIgnoreCase("FF_START"))
        {
            inside = true;
        }
        else if (lumpName.equalsIgnoreCase("F_END") || lumpName.equalsIgnoreCase("FF_END"))
        {
            inside = false;
        }
        else if (inside)
        {
            flats.put(lumpName.toUpperCase(), i);
        }
    }
    return flats;
}

DoomMapMedia *DoomMapMediaPersistence::importMedia(PersistenceElement &wad, const WadDirectory &directory,
                                                   const DoomMap &map)
{
    return importMedia(wad, directory, map, java::ArrayList<java::String>());
}

DoomMapMedia *DoomMapMediaPersistence::importMedia(PersistenceElement &wad, const WadDirectory &directory,
                                                   const DoomMap &map,
                                                   const java::ArrayList<java::String> &otherTextureNames)
{
    const int playpal = directory.findLump("PLAYPAL");
    if (playpal < 0)
    {
        throw java::IOException("DoomMapMediaPersistence: the WAD has no PLAYPAL");
    }
    seekLump(wad, directory.getLump(playpal));
    RGBColorPalette *palette = DoomPalettePersistence::importPalette(wad, directory.getLump(playpal).getSize());
    try
    {
        java::ArrayList<java::String> textureNames;
        for (int i = 0; i < map.getLineSides().size(); i++)
        {
            const DoomLineSide &side = map.getLineSides().get(i);
            addName(textureNames, side.getUpperTexture());
            addName(textureNames, side.getMiddleTexture());
            addName(textureNames, side.getLowerTexture());
        }
        for (int i = 0; i < otherTextureNames.size(); i++)
        {
            addName(textureNames, otherTextureNames.get(i));
        }
        const java::ArrayList<DoomTextureDefinition> definitions = importDefinitions(wad, directory);
        java::ArrayList<DoomPicture> textures;
        for (int i = 0; i < textureNames.size(); i++)
        {
            textures.add(importTexture(wad, directory, definitions, textureNames.get(i)));
        }
        java::ArrayList<java::String> flatNames;
        for (int i = 0; i < map.getSectors().size(); i++)
        {
            addName(flatNames, map.getSectors().get(i).getFloorFlat());
            addName(flatNames, map.getSectors().get(i).getCeilingFlat());
        }
        java::ArrayList<java::String> drawnFlatNames;
        for (int i = 0; i < flatNames.size(); i++)
        {
            if (!flatNames.get(i).equalsIgnoreCase(map.getSkyBackground().getFlat()))
            {
                drawnFlatNames.add(flatNames.get(i));
            }
        }
        flatNames = drawnFlatNames;
        const java::HashMap<java::String, int> flatIndex = indexFlats(directory);
        java::ArrayList<DoomPicture> flats;
        for (int i = 0; i < flatNames.size(); i++)
        {
            const int lump = flatIndex.getOrDefault(flatNames.get(i).toUpperCase(), -1);
            if (lump < 0)
            {
                flats.add(DoomPicture());
                continue;
            }
            seekLump(wad, directory.getLump(lump));
            flats.add(DoomPicturePersistence::importFlat(wad, directory.getLump(lump).getSize()));
        }
        const DoomPicture sky = importTexture(wad, directory, definitions, map.getSkyBackground().getTexture());
        return new DoomMapMedia(palette, textureNames, textures, flatNames, flats, sky);
    }
    catch (...)
    {
        delete palette;
        throw;
    }
}
