#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

int DoomTextureLumpPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory, int lump)
{
    if (wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("DoomTextureLumpPersistence: can not seek the lump ") +
                                directory.getLump(lump).getName());
    }
    return directory.getLump(lump).getSize();
}

DoomPicture DoomTextureLumpPersistence::importPicture(PersistenceElement &wad, const WadDirectory &directory,
                                                      int lump, bool flat)
{
    if (lump < 0)
    {
        return DoomPicture();
    }
    const int size = seekLump(wad, directory, lump);
    return flat ? DoomPicturePersistence::importFlat(wad, size) : DoomPicturePersistence::importPicture(wad, size);
}

DoomTextureLump *DoomTextureLumpPersistence::importTextureLump(PersistenceElement &wad, const WadDirectory &directory,
                                                               int lump)
{
    const java::ArrayList<int> kinds = DoomLumpKinds::classify(directory);
    const int kind = lump >= 0 && lump < kinds.size() ? kinds.get(lump) : DoomLumpKinds::MARKER;
    if (kind == DoomLumpKinds::FLAT)
    {
        return importFlat(wad, directory, kinds, lump);
    }
    if (kind == DoomLumpKinds::WALL_PATCH)
    {
        return importWallPatch(wad, directory, lump);
    }
    throw java::IOException(java::String("DoomTextureLumpPersistence: lump ") +
                            java::String::valueOf(static_cast<long>(lump)) + " is not a flat or a patch of the walls");
}

DoomTextureLump *DoomTextureLumpPersistence::importFlat(PersistenceElement &wad, const WadDirectory &directory,
                                                        const java::ArrayList<int> &kinds, int lump)
{
    const java::String name = directory.getLump(lump).getName();
    const java::HashMap<java::String, int> flatIndex = DoomMapMediaPersistence::indexFlats(directory);
    java::ArrayList<java::String> names;
    java::ArrayList<DoomPicture> frames;
    const DoomPictureAnimationRange *ranges = DoomPictureAnimationRangeUtil::values();
    for (int r = 0; r < DoomPictureAnimationRangeUtil::COUNT; r++)
    {
        const DoomPictureAnimationRange range = ranges[r];
        const int first = flatIndex.getOrDefault(DoomPictureAnimationRangeUtil::getFirstName(range), -1);
        const int last = flatIndex.getOrDefault(DoomPictureAnimationRangeUtil::getLastName(range), -1);
        if (!DoomPictureAnimationRangeUtil::isFlat(range) || first < 0 || last <= first || lump < first ||
            lump > last)
        {
            continue;
        }
        int own = 0;
        for (int i = first; i <= last; i++)
        {
            if (kinds.get(i) != DoomLumpKinds::FLAT)
            {
                continue;
            }
            if (i == lump)
            {
                own = frames.size();
            }
            names.add(directory.getLump(i).getName());
            frames.add(importPicture(wad, directory, i, true));
        }
        return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(),
                                   DoomPictureAnimationRangeUtil::name(range), names,
                                   java::ArrayList<java::String>(), frames, own);
    }
    names.add(name);
    frames.add(importPicture(wad, directory, lump, true));
    return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(), "", names,
                               java::ArrayList<java::String>(), frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallPatch(PersistenceElement &wad, const WadDirectory &directory,
                                                             int lump)
{
    const java::String name = directory.getLump(lump).getName();
    const java::ArrayList<DoomTextureDefinition> definitions =
        DoomMapMediaPersistence::importDefinitions(wad, directory);
    java::HashMap<java::String, int> places;
    for (int i = 0; i < definitions.size(); i++)
    {
        const java::String definitionName = definitions.get(i).getName().toUpperCase();
        if (!places.containsKey(definitionName))
        {
            places.put(definitionName, i);
        }
    }
    const DoomPictureAnimationRange *ranges = DoomPictureAnimationRangeUtil::values();
    for (int r = 0; r < DoomPictureAnimationRangeUtil::COUNT; r++)
    {
        const DoomPictureAnimationRange range = ranges[r];
        const int first = places.getOrDefault(DoomPictureAnimationRangeUtil::getFirstName(range), -1);
        const int last = places.getOrDefault(DoomPictureAnimationRangeUtil::getLastName(range), -1);
        if (DoomPictureAnimationRangeUtil::isFlat(range) || first < 0 || last <= first)
        {
            continue;
        }
        for (int i = first; i <= last; i++)
        {
            const java::ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
            for (int p = 0; p < patches.size(); p++)
            {
                if (patches.get(p).getPatchName().equalsIgnoreCase(name))
                {
                    return importWallAnimation(wad, directory, lump, range, definitions, first, last, i - first, p);
                }
            }
        }
    }
    java::ArrayList<java::String> names;
    names.add(name);
    java::ArrayList<DoomPicture> frames;
    frames.add(importPicture(wad, directory, lump, false));
    return new DoomTextureLump(name, DoomTextureLump::WALL_PATCH, directory.getLump(lump).getSize(), "", names,
                               java::ArrayList<java::String>(), frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallAnimation(
    PersistenceElement &wad, const WadDirectory &directory, int lump, DoomPictureAnimationRange range,
    const java::ArrayList<DoomTextureDefinition> &definitions, int first, int last, int own, int place)
{
    java::ArrayList<java::String> names;
    java::ArrayList<java::String> textures;
    java::ArrayList<DoomPicture> frames;
    for (int i = first; i <= last; i++)
    {
        const java::ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
        const java::String patchName = place < patches.size() ? patches.get(place).getPatchName() : java::String("");
        names.add(patchName);
        textures.add(definitions.get(i).getName());
        const int frameLump = i - first == own ? lump : patchName.isEmpty() ? -1 : directory.findLump(patchName);
        frames.add(importPicture(wad, directory, frameLump, false));
    }
    return new DoomTextureLump(directory.getLump(lump).getName(), DoomTextureLump::WALL_PATCH,
                               directory.getLump(lump).getSize(), DoomPictureAnimationRangeUtil::name(range), names,
                               textures, frames, own);
}
