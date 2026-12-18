#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"

BOOLEAN DoomTextureLumpPersistence::seekLump(PersistenceElement &wad, const WadDirectory &directory, long lump,
                                             long *outSize, String *outProblem)
{
    if ( wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK ) {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomTextureLumpPersistence: can not seek the lump ";
        *outProblem += directory.getLump(lump).getName();
        return FALSE;
    }
    *outSize = directory.getLump(lump).getSize();
    return TRUE;
}

BOOLEAN DoomTextureLumpPersistence::importPicture(PersistenceElement &wad, const WadDirectory &directory, long lump,
                                                  BOOLEAN flat, DoomPicture *outPicture, String *outProblem)
{
    long size = 0;

    if ( lump < 0 ) {
        *outPicture = DoomPicture();
        return TRUE;
    }
    if ( !seekLump(wad, directory, lump, &size, outProblem) ) {
        return FALSE;
    }
    if ( flat ) {
        return DoomPicturePersistence::importFlat(wad, size, outPicture, outProblem);
    }
    return DoomPicturePersistence::importPicture(wad, size, outPicture, outProblem);
}

DoomTextureLump *DoomTextureLumpPersistence::importTextureLump(PersistenceElement &wad, const WadDirectory &directory,
                                                               long lump, String *outProblem)
{
    const ArrayList<long> kinds = DoomLumpKinds::classify(directory);
    long kind = DoomLumpKinds::MARKER;

    if ( lump >= 0 && lump < kinds.size() ) {
        kind = kinds.get(lump);
    }
    if ( kind == DoomLumpKinds::FLAT ) {
        return importFlat(wad, directory, kinds, lump, outProblem);
    }
    if ( kind == DoomLumpKinds::WALL_PATCH ) {
        return importWallPatch(wad, directory, lump, outProblem);
    }
    *outProblem = "DoomTextureLumpPersistence: lump ";
    *outProblem += String::valueOf(lump);
    *outProblem += " is not a flat or a patch of the walls";
    return NULL;
}

DoomTextureLump *DoomTextureLumpPersistence::importFlat(PersistenceElement &wad, const WadDirectory &directory,
                                                        const ArrayList<long> &kinds, long lump,
                                                        String *outProblem)
{
    const String name = directory.getLump(lump).getName();
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    DoomPicture picture;
    long r;
    long i;

    for ( r = 0; r < DoomPictureAnimationRange::COUNT; r++ ) {
        const DoomPictureAnimationRange range((DoomPictureAnimationRange::Value)r);
        const long first = DoomMapMediaPersistence::findFlat(directory, range.getFirstName());
        const long last = DoomMapMediaPersistence::findFlat(directory, range.getLastName());
        long own = 0;

        if ( !range.isFlat() || first < 0 || last <= first || lump < first || lump > last ) {
            continue;
        }
        for ( i = first; i <= last; i++ ) {
            if ( kinds.get(i) != DoomLumpKinds::FLAT ) {
                continue;
            }
            if ( i == lump ) {
                own = frames.size();
            }
            names.add(directory.getLump(i).getName());
            if ( !importPicture(wad, directory, i, TRUE, &picture, outProblem) ) {
                return NULL;
            }
            frames.add(picture);
        }
        return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(),
                                   String(range.name()), names, ArrayList<String>(), frames, own);
    }
    names.add(name);
    if ( !importPicture(wad, directory, lump, TRUE, &picture, outProblem) ) {
        return NULL;
    }
    frames.add(picture);
    return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(), String(""), names,
                               ArrayList<String>(), frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallPatch(PersistenceElement &wad, const WadDirectory &directory,
                                                             long lump, String *outProblem)
{
    const String name = directory.getLump(lump).getName();
    ArrayList<DoomTextureDefinition> definitions;
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    DoomPicture picture;
    long r;
    long i;
    long p;

    if ( !DoomMapMediaPersistence::importDefinitions(wad, directory, &definitions, outProblem) ) {
        return NULL;
    }
    for ( r = 0; r < DoomPictureAnimationRange::COUNT; r++ ) {
        const DoomPictureAnimationRange range((DoomPictureAnimationRange::Value)r);
        const long first = DoomMapMediaPersistence::findDefinition(definitions, range.getFirstName());
        const long last = DoomMapMediaPersistence::findDefinition(definitions, range.getLastName());

        if ( range.isFlat() || first < 0 || last <= first ) {
            continue;
        }
        for ( i = first; i <= last; i++ ) {
            const ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
            for ( p = 0; p < patches.size(); p++ ) {
                if ( patches.get(p).getPatchName().equalsIgnoreCase(name) ) {
                    return importWallAnimation(wad, directory, lump, range, definitions, first, last, i - first, p,
                                               outProblem);
                }
            }
        }
    }
    names.add(name);
    if ( !importPicture(wad, directory, lump, FALSE, &picture, outProblem) ) {
        return NULL;
    }
    frames.add(picture);
    return new DoomTextureLump(name, DoomTextureLump::WALL_PATCH, directory.getLump(lump).getSize(), String(""),
                               names, ArrayList<String>(), frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallAnimation(
    PersistenceElement &wad, const WadDirectory &directory, long lump, const DoomPictureAnimationRange &range,
    const ArrayList<DoomTextureDefinition> &definitions, long first, long last, long own, long place,
    String *outProblem)
{
    ArrayList<String> names;
    ArrayList<String> textures;
    ArrayList<DoomPicture> frames;
    DoomPicture picture;
    long i;

    for ( i = first; i <= last; i++ ) {
        const ArrayList<DoomPatchPlacement> &patches = definitions.get(i).getPatches();
        String patchName;
        long frameLump = -1;

        if ( place < patches.size() ) {
            patchName = patches.get(place).getPatchName();
        }
        names.add(patchName);
        textures.add(definitions.get(i).getName());
        if ( i - first == own ) {
            frameLump = lump;
        }
        else if ( !patchName.isEmpty() ) {
            frameLump = directory.findLump(patchName);
        }
        if ( !importPicture(wad, directory, frameLump, FALSE, &picture, outProblem) ) {
            return NULL;
        }
        frames.add(picture);
    }
    return new DoomTextureLump(directory.getLump(lump).getName(), DoomTextureLump::WALL_PATCH,
                               directory.getLump(lump).getSize(), String(range.name()), names, textures, frames,
                               own);
}
