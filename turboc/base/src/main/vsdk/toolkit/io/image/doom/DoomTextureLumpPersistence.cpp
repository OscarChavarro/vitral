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
                                             long *outSizeRef, String *outProblemRef)
{
    if ( wad.seek(directory.getLump(lump).getPosition()) != PERSISTENCE_OK ) {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomTextureLumpPersistence: can not seek the lump ";
        *outProblemRef += directory.getLump(lump).getName();
        return FALSE;
    }
    *outSizeRef = directory.getLump(lump).getSize();
    return TRUE;
}

BOOLEAN DoomTextureLumpPersistence::importPicture(PersistenceElement &wad, const WadDirectory &directory, long lump,
                                                  BOOLEAN flat, DoomPicture *outPictureRef, String *outProblemRef)
{
    long size = 0;

    if ( lump < 0 ) {
        *outPictureRef = DoomPicture();
        return TRUE;
    }
    if ( !seekLump(wad, directory, lump, &size, outProblemRef) ) {
        return FALSE;
    }
    if ( flat ) {
        return DoomPicturePersistence::importFlat(wad, size, outPictureRef, outProblemRef);
    }
    return DoomPicturePersistence::importPicture(wad, size, outPictureRef, outProblemRef);
}

DoomTextureLump *DoomTextureLumpPersistence::importTextureLump(PersistenceElement &wad, const WadDirectory &directory,
                                                               long lump, String *outProblemRef)
{
    const ArrayList<long> kinds = DoomLumpKinds::classify(directory);
    long kind = DoomLumpKinds::MARKER;

    if ( lump >= 0 && lump < kinds.size() ) {
        kind = kinds.get(lump);
    }
    if ( kind == DoomLumpKinds::FLAT ) {
        return importFlat(wad, directory, kinds, lump, outProblemRef);
    }
    if ( kind == DoomLumpKinds::WALL_PATCH ) {
        return importWallPatch(wad, directory, lump, outProblemRef);
    }
    if ( kind == DoomLumpKinds::SPRITE ) {
        return importSprite(wad, directory, kinds, lump, outProblemRef);
    }
    if ( kind == DoomLumpKinds::HUD_PICTURE ) {
        return importStillTexture(wad, directory, lump, DoomTextureLump::HUD, outProblemRef);
    }
    if ( kind == DoomLumpKinds::GUI_PICTURE ) {
        return importStillTexture(wad, directory, lump, DoomTextureLump::GUI, outProblemRef);
    }
    if ( kind == DoomLumpKinds::FONT_PICTURE ) {
        return importStillTexture(wad, directory, lump, DoomTextureLump::FONT, outProblemRef);
    }
    *outProblemRef = "DoomTextureLumpPersistence: lump ";
    *outProblemRef += String::valueOf(lump);
    *outProblemRef += " is not a picture of a texture, a sprite, the HUD, the GUI or a font";
    return NULL;
}

DoomTextureLump *DoomTextureLumpPersistence::importStillTexture(PersistenceElement &wad,
                                                                const WadDirectory &directory, long lump,
                                                                long kind, String *outProblemRef)
{
    const String name = directory.getLump(lump).getName();
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    DoomPicture picture;

    names.add(name);
    if ( !importPicture(wad, directory, lump, kind == DoomTextureLump::FLAT, &picture, outProblemRef) ) {
        return NULL;
    }
    frames.add(picture);
    return new DoomTextureLump(name, kind, directory.getLump(lump).getSize(), String(""), names, ArrayList<String>(),
                               frames, 0);
}

DoomTextureLump *DoomTextureLumpPersistence::importFlat(PersistenceElement &wad, const WadDirectory &directory,
                                                        const ArrayList<long> &kinds, long lump,
                                                        String *outProblemRef)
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
            if ( !importPicture(wad, directory, i, TRUE, &picture, outProblemRef) ) {
                return NULL;
            }
            frames.add(picture);
        }
        return new DoomTextureLump(name, DoomTextureLump::FLAT, directory.getLump(lump).getSize(),
                                   String(range.name()), names, ArrayList<String>(), frames, own);
    }
    return importStillTexture(wad, directory, lump, DoomTextureLump::FLAT, outProblemRef);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallPatch(PersistenceElement &wad, const WadDirectory &directory,
                                                             long lump, String *outProblemRef)
{
    const String name = directory.getLump(lump).getName();
    ArrayList<DoomTextureDefinition> definitions;
    long r;
    long i;
    long p;

    if ( !DoomMapMediaPersistence::importDefinitions(wad, directory, &definitions, outProblemRef) ) {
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
                                               outProblemRef);
                }
            }
        }
    }
    return importStillTexture(wad, directory, lump, DoomTextureLump::WALL_PATCH, outProblemRef);
}

DoomTextureLump *DoomTextureLumpPersistence::importWallAnimation(
    PersistenceElement &wad, const WadDirectory &directory, long lump, const DoomPictureAnimationRange &range,
    const ArrayList<DoomTextureDefinition> &definitions, long first, long last, long own, long place,
    String *outProblemRef)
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
        if ( !importPicture(wad, directory, frameLump, FALSE, &picture, outProblemRef) ) {
            return NULL;
        }
        frames.add(picture);
    }
    return new DoomTextureLump(directory.getLump(lump).getName(), DoomTextureLump::WALL_PATCH,
                               directory.getLump(lump).getSize(), String(range.name()), names, textures, frames,
                               own);
}

int DoomTextureLumpPersistence::angleAt(const String &name, int place)
{
    char digit;

    if ( name.length() <= place + 1 ) {
        return -1;
    }
    digit = name.charAt(place + 1);
    return digit >= '0' && digit <= '8' ? digit - '0' : -1;
}

DoomTextureLump *DoomTextureLumpPersistence::importSprite(PersistenceElement &wad, const WadDirectory &directory,
                                                          const ArrayList<long> &kinds, long lump,
                                                          String *outProblemRef)
{
    const String name = directory.getLump(lump).getName();
    const long size = directory.getLump(lump).getSize();
    const int ownAngle = angleAt(name, 4);
    ArrayList<String> names;
    ArrayList<DoomPicture> frames;
    ArrayList<BOOLEAN> framesMirrored;
    // For each letter, the lump drawn from the angle, or -1, and whether it is the second picture of its name
    ArrayList<long> chosenLumps;
    ArrayList<BOOLEAN> chosenMirrors;
    DoomPicture picture;
    String sprite;
    int angle = ownAngle;
    int letter;
    int place;
    long own = 0;
    long i;

    if ( name.length() < 6 || ownAngle < 0 ) {
        names.add(name);
        if ( !importPicture(wad, directory, lump, FALSE, &picture, outProblemRef) ) {
            return NULL;
        }
        frames.add(picture);
        framesMirrored.add(FALSE);
        return new DoomTextureLump(name, DoomTextureLump::SPRITE, size, String(""), names, ArrayList<String>(),
                                   frames, 0, 0, framesMirrored);
    }
    sprite = name.substring(0, 4);
    if ( ownAngle == 0 ) {
        angle = 1;
    }
    for ( letter = 0; letter < LETTERS; letter++ ) {
        chosenLumps.add(-1);
        chosenMirrors.add(FALSE);
    }
    for ( i = 0; i < directory.getLumpCount(); i++ ) {
        const String other = directory.getLump(i).getName();
        if ( kinds.get(i) != DoomLumpKinds::SPRITE || other.length() < 6 || !other.startsWith(sprite.c_str()) ) {
            continue;
        }
        for ( place = 4; place + 1 < other.length() && place <= 6; place += 2 ) {
            const int otherAngle = angleAt(other, place);
            if ( otherAngle == 0 || otherAngle == angle ) {
                letter = (unsigned char)other.charAt(place);
                chosenLumps.set(letter, i);
                chosenMirrors.set(letter, place == 6);
            }
        }
    }
    letter = (unsigned char)name.charAt(4);
    chosenLumps.set(letter, lump);
    chosenMirrors.set(letter, FALSE);
    for ( letter = 0; letter < LETTERS; letter++ ) {
        const long frameLump = chosenLumps.get(letter);
        const BOOLEAN mirror = chosenMirrors.get(letter);

        if ( frameLump < 0 ) {
            continue;
        }
        if ( frameLump == lump && !mirror ) {
            own = frames.size();
        }
        names.add(directory.getLump(frameLump).getName());
        if ( !importPicture(wad, directory, frameLump, FALSE, &picture, outProblemRef) ) {
            return NULL;
        }
        if ( mirror ) {
            picture = mirrored(picture);
        }
        frames.add(picture);
        framesMirrored.add(mirror);
    }
    return new DoomTextureLump(name, DoomTextureLump::SPRITE, size, sprite, names, ArrayList<String>(), frames, own,
                               angle, framesMirrored);
}

DoomPicture DoomTextureLumpPersistence::mirrored(const DoomPicture &picture)
{
    const long width = picture.getWidth();
    const long height = picture.getHeight();
    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    long x;
    long y;

    for ( y = 0; y < height; y++ ) {
        for ( x = width - 1; x >= 0; x-- ) {
            indexes.add((unsigned char)picture.getIndex(x, y));
            opaque.add((unsigned char)(picture.isOpaque(x, y) ? 1 : 0));
        }
    }
    return DoomPicture(width, height, width - picture.getLeftOffset(), picture.getTopOffset(), indexes, opaque);
}
