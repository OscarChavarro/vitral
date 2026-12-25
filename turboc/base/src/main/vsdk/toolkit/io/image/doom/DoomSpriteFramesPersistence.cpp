#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomSpriteFramesPersistence.h"

DoomSpriteFrames *DoomSpriteFramesPersistence::importSpriteFrames(PersistenceElement &wad,
                                                                  const WadDirectory &directory,
                                                                  const ArrayList<String> &sprites,
                                                                  String *outProblemRef)
{
    long k;
    ArrayList<String> names;
    ArrayList<long> lumps;
    BOOLEAN inside = FALSE;
    for (long i = 0; i < directory.getLumpCount(); i++)
    {
        const String name = directory.getLump(i).getName().toUpperCase();
        if (name.equals("S_START") || name.equals("SS_START"))
        {
            inside = TRUE;
            continue;
        }
        if (name.equals("S_END") || name.equals("SS_END"))
        {
            inside = FALSE;
            continue;
        }
        BOOLEAN wanted = FALSE;
        for (k = 0; inside && !wanted && k < sprites.size(); k++)
        {
            wanted = name.startsWith(sprites.get(k).toUpperCase().c_str());
        }
        if (!wanted)
        {
            continue;
        }
        // The last lump of a name
        long known = -1;
        for (k = 0; k < names.size() && known < 0; k++)
        {
            known = names.get(k).equals(name) ? k : -1;
        }
        if (known < 0)
        {
            names.add(name);
            lumps.add(i);
        }
        else
        {
            lumps.set(known, i);
        }
    }
    ArrayList<DoomPicture> pictures;
    for (k = 0; k < lumps.size(); k++)
    {
        const WadLump &lump = directory.getLump(lumps.get(k));
        DoomPicture picture;

        if (wad.seek(lump.getPosition()) != PERSISTENCE_OK)
        {
            // C++ port note: one String temporary per statement (gcc 2.7.2)
            *outProblemRef = "DoomSpriteFramesPersistence: can not seek the lump ";
            *outProblemRef += lump.getName();
            return NULL;
        }
        if (!DoomPicturePersistence::importPicture(wad, lump.getSize(), &picture, outProblemRef))
        {
            return NULL;
        }
        pictures.add(picture);
    }
    return new DoomSpriteFrames(names, pictures);
}
