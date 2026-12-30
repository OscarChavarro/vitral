#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomWadPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadHeader.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"

const char *const DoomWadPersistence::CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
const char *const DoomWadPersistence::DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
const char *const DoomWadPersistence::PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
const char *const DoomWadPersistence::COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
const char *const DoomWadPersistence::TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
const char *const DoomWadPersistence::GEOMETRY_TYPE = "mapGeometry";
const char *const DoomWadPersistence::BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
const char *const DoomWadPersistence::GEOMETRY = "Geometry";
const char *const DoomWadPersistence::BSP_2D = "Bsp2D";
const char *const DoomWadPersistence::LEVELS_TYPE = "maps";
const char *const DoomWadPersistence::FLAT_TEXTURES_TYPE = "flats";
const char *const DoomWadPersistence::WALL_TEXTURES_TYPE = "wallPatches";
const char *const DoomWadPersistence::SPRITES_TYPE = "sprites";
const char *const DoomWadPersistence::HUD_TYPE = "hudPictures";
const char *const DoomWadPersistence::GUI_TYPE = "guiPictures";
const char *const DoomWadPersistence::FONT_TYPE = "fontPictures";
const char *const DoomWadPersistence::DEMOS_TYPE = "demos";
const char *const DoomWadPersistence::SOUNDS_TYPE = "sounds";
const char *const DoomWadPersistence::MIDI_TYPE = "songs";
const char *const DoomWadPersistence::PATCHES_TYPE = "patchTables";
const char *const DoomWadPersistence::PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
const char *const DoomWadPersistence::TEXTURE_DEFINITIONS_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
const char *const DoomWadPersistence::MUSIC_TYPE = "vsdk.toolkit.media.music.MidiSequence";
const char *const DoomWadPersistence::INSTRUMENT_BANK_TYPE =
    "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
const char *const DoomWadPersistence::LEVELS = "Levels";
const char *const DoomWadPersistence::FLAT_TEXTURES = "FlatTextures";
const char *const DoomWadPersistence::WALL_TEXTURES = "WallTextures";
const char *const DoomWadPersistence::SPRITES = "Sprites";
const char *const DoomWadPersistence::HUD = "HUD";
const char *const DoomWadPersistence::GUI = "GUI";
const char *const DoomWadPersistence::FONT = "FONT";
const char *const DoomWadPersistence::DEMOS = "Demos";
const char *const DoomWadPersistence::SOUNDS = "Sounds";
const char *const DoomWadPersistence::MIDI = "MIDI";
const char *const DoomWadPersistence::PATCHES = "Patches";

BOOLEAN DoomWadPersistence::seek(PersistenceElement &wad, long position, String *outProblemRef)
{
    const int status = wad.seek(position);

    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomWadPersistence: can not seek ";
        *outProblemRef += String::valueOf(position);
        *outProblemRef += " (status ";
        *outProblemRef += String::valueOf((long)status);
        *outProblemRef += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomWadPersistence::importWad(PersistenceElement &wad, WadDirectory *outDirectoryRef, String *outProblemRef)
{
    WadHeader header;
    WadDirectory directory;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *contentsLabelRef;
    long patchNamesLump;
    long i;
    long k;

    if (!WadArchivePersistence::importHeader(wad, &header, outProblemRef) ||
        !seek(wad, header.getDirectoryPosition(), outProblemRef) ||
        !WadArchivePersistence::importEntries(wad, header, &directory, outProblemRef))
    {
        return FALSE;
    }
    const ArrayList<long> kinds = DoomLumpKinds::classify(directory);

    ArrayList<long> order;
    patchNamesLump = directory.findLump("PNAMES");
    if (patchNamesLump >= 0)
    {
        order.add(patchNamesLump);
    }
    for (i = 0; i < directory.getLumpCount(); i++)
    {
        if (i != patchNamesLump)
        {
            order.add(i);
        }
    }

    DoomPatchNames patchNames;
    ArrayList<String> foldersRead;
    contentsLabelRef = wad.startLabel(CONTENTS_TYPE, "contents");
    for (k = 0; k < order.size(); k++)
    {
        const long index = order.get(k);
        const long kind = kinds.get(index);
        /// BORROW: result of `DoomWadPersistence::folderOf`; valid in this function; never deleted
        /// here.
        const char *const folderRef = folderOf(kind);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef;
        String type;
        String name;

        if (!isRead(directory, kinds, index) || (folderRef != NULL && foldersRead.contains(String(folderRef))))
        {
            continue;
        }
        // C++ port note: the type and the name of the label are chosen before, without class temporaries in a
        // conditional expression (Turbo C++ 3.0)
        if (folderRef == NULL)
        {
            type = labelType(kind);
            name = directory.getLump(index).getName();
        }
        else
        {
            type = folderType(kind);
            name = folderRef;
        }
        // One label per entry of contents, opened here, so that each entry is an iteration of this loop
        labelRef = wad.startLabel(type.c_str(), name.c_str());
        if (folderRef == NULL)
        {
            tryImportLump(wad, directory, index, kind, patchNames);
        }
        else
        {
            foldersRead.add(String(folderRef));
            importFolder(wad, directory, kinds, order, k, patchNames);
        }
        wad.endLabel(labelRef);
    }
    wad.endLabel(contentsLabelRef);
    *outDirectoryRef = directory;
    return TRUE;
}

void DoomWadPersistence::importFolder(PersistenceElement &wad, const WadDirectory &directory,
                                      const ArrayList<long> &kinds, const ArrayList<long> &order,
                                      long first, DoomPatchNames &patchNames)
{
    /// BORROW: result of `DoomWadPersistence::folderOf`; valid in this function; never deleted
    /// here.
    const char *const folderRef = folderOf(kinds.get(order.get(first)));
    long k;

    for (k = first; k < order.size(); k++)
    {
        const long i = order.get(k);
        /// BORROW: result of `DoomWadPersistence::folderOf`; valid in this function; never deleted
        /// here.
        const char *const lumpFolderRef = folderOf(kinds.get(i));

        if (isRead(directory, kinds, i) && lumpFolderRef != NULL && String(folderRef).equals(lumpFolderRef))
        {
            const String type = labelType(kinds.get(i));
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel *labelRef = wad.startLabel(type.c_str(), directory.getLump(i).getName().c_str());
            tryImportLump(wad, directory, i, kinds.get(i), patchNames);
            wad.endLabel(labelRef);
        }
    }
}

BOOLEAN DoomWadPersistence::isRead(const WadDirectory &directory, const ArrayList<long> &kinds, long index)
{
    const long kind = kinds.get(index);

    return kind != DoomLumpKinds::MARKER && kind != DoomLumpKinds::MAP_DATA &&
           (kind == DoomLumpKinds::MAP || directory.getLump(index).getSize() > 0);
}

const char *DoomWadPersistence::folderOf(long kind)
{
    switch (kind)
    {
    case DoomLumpKinds::MAP:
        return LEVELS;
    case DoomLumpKinds::FLAT:
        return FLAT_TEXTURES;
    case DoomLumpKinds::WALL_PATCH:
        return WALL_TEXTURES;
    case DoomLumpKinds::SPRITE:
        return SPRITES;
    case DoomLumpKinds::HUD_PICTURE:
        return HUD;
    case DoomLumpKinds::TEXT_SCREEN:
    case DoomLumpKinds::GUI_PICTURE:
        return GUI;
    case DoomLumpKinds::FONT_PICTURE:
        return FONT;
    case DoomLumpKinds::DEMO:
        return DEMOS;
    case DoomLumpKinds::SOUND:
    case DoomLumpKinds::PC_SPEAKER_SOUND:
        return SOUNDS;
    case DoomLumpKinds::MUSIC:
        return MIDI;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    case DoomLumpKinds::PATCH_NAMES:
        return PATCHES;
    default:
        return NULL;
    }
}

const char *DoomWadPersistence::folderType(long kind)
{
    switch (kind)
    {
    case DoomLumpKinds::MAP:
        return LEVELS_TYPE;
    case DoomLumpKinds::FLAT:
        return FLAT_TEXTURES_TYPE;
    case DoomLumpKinds::SPRITE:
        return SPRITES_TYPE;
    case DoomLumpKinds::HUD_PICTURE:
        return HUD_TYPE;
    case DoomLumpKinds::TEXT_SCREEN:
    case DoomLumpKinds::GUI_PICTURE:
        return GUI_TYPE;
    case DoomLumpKinds::FONT_PICTURE:
        return FONT_TYPE;
    case DoomLumpKinds::DEMO:
        return DEMOS_TYPE;
    case DoomLumpKinds::SOUND:
    case DoomLumpKinds::PC_SPEAKER_SOUND:
        return SOUNDS_TYPE;
    case DoomLumpKinds::MUSIC:
        return MIDI_TYPE;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    case DoomLumpKinds::PATCH_NAMES:
        return PATCHES_TYPE;
    default:
        return WALL_TEXTURES_TYPE;
    }
}

void DoomWadPersistence::tryImportLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                                       DoomPatchNames &patchNames)
{
    String lumpProblem;

    // The lump stays as what was read of it
    importLump(wad, directory, index, kind, patchNames, &lumpProblem);
}

String DoomWadPersistence::labelType(long kind)
{
    switch (kind)
    {
    case DoomLumpKinds::PALETTE:
        return PALETTES_TYPE;
    case DoomLumpKinds::COLOR_MAPS:
        return COLOR_MAPS_TYPE;
    case DoomLumpKinds::TEXT_SCREEN:
        return TEXT_SCREEN_TYPE;
    case DoomLumpKinds::DEMO:
        return DEMO_TYPE;
    case DoomLumpKinds::MUSIC:
        return MUSIC_TYPE;
    case DoomLumpKinds::INSTRUMENT_BANK:
        return INSTRUMENT_BANK_TYPE;
    case DoomLumpKinds::PATCH_NAMES:
        return PATCH_NAMES_TYPE;
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
        return TEXTURE_DEFINITIONS_TYPE;
    default:
        return DoomLumpKinds::getName(kind);
    }
}

BOOLEAN DoomWadPersistence::importLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                                       DoomPatchNames &patchNames, String *outProblemRef)
{
    const WadLump &lump = directory.getLump(index);
    const long size = lump.getSize();
    BOOLEAN imported;

    if (kind == DoomLumpKinds::MAP)
    {
        return importMapLumps(wad, directory, index, outProblemRef);
    }
    if (!seek(wad, lump.getPosition(), outProblemRef))
    {
        return FALSE;
    }
    switch (kind)
    {
    case DoomLumpKinds::PALETTE:
    {
        ArrayList<RGBColorPalette *> palettes;
        long k;
        imported = DoomPalettePersistence::importPalettes(wad, size, &palettes, outProblemRef);
        for (k = 0; k < palettes.size(); k++)
        {
            delete palettes.get(k);
        }
        break;
    }
    case DoomLumpKinds::COLOR_MAPS:
    {
        /// OWN: deleted in this function.
        DoomColorMaps *colorMaps = DoomColorMapPersistence::importColorMaps(wad, size, outProblemRef);
        imported = colorMaps != NULL;
        delete colorMaps;
        break;
    }
    case DoomLumpKinds::TEXT_SCREEN:
    {
        /// OWN: deleted in this function.
        DoomTextScreen *screen = DoomTextScreenPersistence::importTextScreen(wad, size, outProblemRef);
        imported = screen != NULL;
        delete screen;
        break;
    }
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    {
        ArrayList<DoomTextureDefinition> textures;
        imported = DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames, &textures,
                                                                              outProblemRef);
        break;
    }
    case DoomLumpKinds::PATCH_NAMES:
    {
        DoomPatchNames names;
        imported = DoomTextureDefinitionPersistence::importPatchNames(wad, size, &names, outProblemRef);
        if (imported)
        {
            patchNames.addAll(names);
        }
        break;
    }
    case DoomLumpKinds::FLAT:
    {
        DoomPicture flat;
        imported = DoomPicturePersistence::importFlat(wad, size, &flat, outProblemRef);
        break;
    }
    case DoomLumpKinds::SOUND:
    {
        /// OWN: deleted in this function.
        PcmSound *sound = DmxSoundPersistence::importSound(wad, size, outProblemRef);
        imported = sound != NULL;
        delete sound;
        break;
    }
    case DoomLumpKinds::PC_SPEAKER_SOUND:
    {
        /// OWN: deleted in this function.
        PcSpeakerSound *sound = DmxPcSpeakerPersistence::importSound(wad, size, outProblemRef);
        imported = sound != NULL;
        delete sound;
        break;
    }
    case DoomLumpKinds::MUSIC:
    {
        MusPersistence reader;
        /// OWN: deleted in this function.
        MidiSequence *music = reader.importMus(wad, size, outProblemRef);
        imported = music != NULL;
        delete music;
        break;
    }
    case DoomLumpKinds::DEMO:
    {
        /// OWN: deleted in this function.
        DoomDemo *demo = DoomDemoPersistence::importDemo(wad, size, outProblemRef);
        imported = demo != NULL;
        delete demo;
        break;
    }
    case DoomLumpKinds::INSTRUMENT_BANK:
    {
        /// OWN: deleted in this function.
        FmInstrumentBank *bank = DmxInstrumentBankPersistence::importInstrumentBank(wad, size, outProblemRef);
        imported = bank != NULL;
        delete bank;
        break;
    }
    case DoomLumpKinds::GUS_PATCHES:
    {
        /// OWN: deleted in this function.
        SampledInstrumentMap *patches = DmxGusPatchMapPersistence::importPatchMap(
            wad, size, DmxGusPatchMapPersistence::WHOLE_MEMORY, outProblemRef);
        imported = patches != NULL;
        delete patches;
        break;
    }
    default:
    {
        DoomPicture picture;
        imported = DoomPicturePersistence::importPicture(wad, size, &picture, outProblemRef);
        break;
    }
    }
    return imported;
}

BOOLEAN DoomWadPersistence::seekMapLump(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                        long distance, long *outSizeRef, String *outProblemRef)
{
    const WadLump &lump = directory.getLump(marker + distance);

    if (!seek(wad, lump.getPosition(), outProblemRef))
    {
        return FALSE;
    }
    *outSizeRef = lump.getSize();
    return TRUE;
}

BOOLEAN DoomWadPersistence::importMapLumps(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                           String *outProblemRef)
{
    const long behavior = marker + DoomMapPersistence::BEHAVIOR_LUMP;
    long size;

    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        *outProblemRef = "DoomWadPersistence: no map at lump ";
        *outProblemRef += String::valueOf(marker);
        return FALSE;
    }
    if (behavior < directory.getLumpCount() && directory.getLump(behavior).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        *outProblemRef = "DoomWadPersistence: ";
        *outProblemRef += directory.getLump(marker).getName();
        *outProblemRef += " is a map of Hexen";
        return FALSE;
    }

    ArrayList<DoomMapThing> things;
    ArrayList<DoomLine> lines;
    ArrayList<DoomLineSide> sides;
    ArrayList<Vector2Di> vertices;
    ArrayList<DoomBspLineSegment> segs;
    ArrayList<DoomBspLeaf> subSectors;
    ArrayList<DoomBspNode> nodes;
    ArrayList<DoomSector> sectors;
    DoomSectorReachRejectionTable reject;
    DoomLineBlockGrid blockMap;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *geometryLabelRef;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *bspLabelRef;

    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::THINGS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importThings(wad, size, &things, outProblemRef))
    {
        return FALSE;
    }
    geometryLabelRef = wad.startLabel(GEOMETRY_TYPE, GEOMETRY);
    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::LINE_DEFS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importLineDefs(wad, size, &lines, outProblemRef) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SIDE_DEFS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importSideDefs(wad, size, &sides, outProblemRef) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::VERTEXES_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importVertices(wad, size, &vertices, outProblemRef) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SECTORS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importSectors(wad, size, &sectors, outProblemRef))
    {
        return FALSE;
    }
    wad.endLabel(geometryLabelRef);
    bspLabelRef = wad.startLabel(BSP_2D_TYPE, BSP_2D);
    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::SEGS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importSegs(wad, size, &segs, outProblemRef) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SUB_SECTORS_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importSubSectors(wad, size, &subSectors, outProblemRef) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::NODES_LUMP, &size, outProblemRef) ||
        !DoomMapPersistence::importNodes(wad, size, &nodes, outProblemRef))
    {
        return FALSE;
    }
    wad.endLabel(bspLabelRef);
    return seekMapLump(wad, directory, marker, DoomMapPersistence::REJECT_LUMP, &size, outProblemRef) &&
           DoomMapPersistence::importReject(wad, size, sectors.size(), &reject, outProblemRef) &&
           seekMapLump(wad, directory, marker, DoomMapPersistence::BLOCK_MAP_LUMP, &size, outProblemRef) &&
           DoomMapPersistence::importBlockMap(wad, size, &blockMap, outProblemRef);
}
