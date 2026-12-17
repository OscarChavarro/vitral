#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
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
#include "vsdk/toolkit/io/music/DmxGusPatchTablePersistence.h"
#include "vsdk/toolkit/io/music/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/io/music/MusPersistence.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"
#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"
#include "vsdk/toolkit/media/music/DmxInstrumentBank.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"

const char *const DoomWadPersistence::CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
const char *const DoomWadPersistence::DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
const char *const DoomWadPersistence::PALETTES_TYPE = "vsdk.toolkit.media.RGBColorPalette[]";
const char *const DoomWadPersistence::COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
const char *const DoomWadPersistence::TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
const char *const DoomWadPersistence::GEOMETRY_TYPE = "mapGeometry";
const char *const DoomWadPersistence::BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
const char *const DoomWadPersistence::GEOMETRY = "Geometry";
const char *const DoomWadPersistence::BSP_2D = "Bsp2D";

BOOLEAN DoomWadPersistence::seek(PersistenceElement &wad, long position, String *outProblem)
{
    const int status = wad.seek(position);

    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomWadPersistence: can not seek ";
        *outProblem += String::valueOf(position);
        *outProblem += " (status ";
        *outProblem += String::valueOf((long)status);
        *outProblem += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomWadPersistence::importWad(PersistenceElement &wad, WadDirectory *outDirectory, String *outProblem)
{
    WadHeader header;
    WadDirectory directory;
    PersistenceLabel *contentsLabel;
    long patchNamesLump;
    long i;
    long k;

    if (!WadArchivePersistence::importHeader(wad, &header, outProblem) ||
        !seek(wad, header.getDirectoryPosition(), outProblem) ||
        !WadArchivePersistence::importEntries(wad, header, &directory, outProblem))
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

    ArrayList<String> patchNames;
    contentsLabel = wad.startLabel(CONTENTS_TYPE, "contents");
    for (k = 0; k < order.size(); k++)
    {
        const long index = order.get(k);
        const long kind = kinds.get(index);
        const WadLump &lump = directory.getLump(index);
        PersistenceLabel *label;
        String lumpProblem;

        if (kind == DoomLumpKinds::MARKER || kind == DoomLumpKinds::MAP_DATA ||
            (kind != DoomLumpKinds::MAP && lump.getSize() <= 0))
        {
            continue;
        }
        const String type = labelType(kind);
        label = wad.startLabel(type.c_str(), lump.getName().c_str());
        // A lump that fails stays as what was read of it
        importLump(wad, directory, index, kind, patchNames, &lumpProblem);
        wad.endLabel(label);
    }
    wad.endLabel(contentsLabel);
    *outDirectory = directory;
    return TRUE;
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
    default:
        return DoomLumpKinds::getName(kind);
    }
}

BOOLEAN DoomWadPersistence::importLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                                       ArrayList<String> &patchNames, String *outProblem)
{
    const WadLump &lump = directory.getLump(index);
    const long size = lump.getSize();
    BOOLEAN imported;

    if (kind == DoomLumpKinds::MAP)
    {
        return importMapLumps(wad, directory, index, outProblem);
    }
    if (!seek(wad, lump.getPosition(), outProblem))
    {
        return FALSE;
    }
    switch (kind)
    {
    case DoomLumpKinds::PALETTE:
    {
        ArrayList<RGBColorPalette *> palettes;
        long k;
        imported = DoomPalettePersistence::importPalettes(wad, size, &palettes, outProblem);
        for (k = 0; k < palettes.size(); k++)
        {
            delete palettes.get(k);
        }
        break;
    }
    case DoomLumpKinds::COLOR_MAPS:
    {
        DoomColorMaps *colorMaps = DoomColorMapPersistence::importColorMaps(wad, size, outProblem);
        imported = colorMaps != NULL;
        delete colorMaps;
        break;
    }
    case DoomLumpKinds::TEXT_SCREEN:
    {
        DoomTextScreen *screen = DoomTextScreenPersistence::importTextScreen(wad, size, outProblem);
        imported = screen != NULL;
        delete screen;
        break;
    }
    case DoomLumpKinds::TEXTURE_DEFINITIONS:
    {
        ArrayList<DoomTextureDefinition> textures;
        imported = DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames, &textures,
                                                                              outProblem);
        break;
    }
    case DoomLumpKinds::PATCH_NAMES:
    {
        ArrayList<String> names;
        imported = DoomTextureDefinitionPersistence::importPatchNames(wad, size, &names, outProblem);
        if (imported)
        {
            patchNames.addAll(names);
        }
        break;
    }
    case DoomLumpKinds::FLAT:
    {
        DoomPicture flat;
        imported = DoomPicturePersistence::importFlat(wad, size, &flat, outProblem);
        break;
    }
    case DoomLumpKinds::SOUND:
    {
        PcmSound *sound = DmxSoundPersistence::importSound(wad, size, outProblem);
        imported = sound != NULL;
        delete sound;
        break;
    }
    case DoomLumpKinds::PC_SPEAKER_SOUND:
    {
        PcSpeakerSound *sound = DmxPcSpeakerPersistence::importSound(wad, size, outProblem);
        imported = sound != NULL;
        delete sound;
        break;
    }
    case DoomLumpKinds::MUSIC:
    {
        MusPersistence reader;
        MidiSequence *music = reader.importMus(wad, size, outProblem);
        imported = music != NULL;
        delete music;
        break;
    }
    case DoomLumpKinds::DEMO:
    {
        DoomDemo *demo = DoomDemoPersistence::importDemo(wad, size, outProblem);
        imported = demo != NULL;
        delete demo;
        break;
    }
    case DoomLumpKinds::INSTRUMENT_BANK:
    {
        DmxInstrumentBank *bank = DmxInstrumentBankPersistence::importInstrumentBank(wad, size, outProblem);
        imported = bank != NULL;
        delete bank;
        break;
    }
    case DoomLumpKinds::GUS_PATCHES:
    {
        DmxGusPatchTable *patches = DmxGusPatchTablePersistence::importPatchTable(wad, size, outProblem);
        imported = patches != NULL;
        delete patches;
        break;
    }
    default:
    {
        DoomPicture picture;
        imported = DoomPicturePersistence::importPicture(wad, size, &picture, outProblem);
        break;
    }
    }
    return imported;
}

BOOLEAN DoomWadPersistence::seekMapLump(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                        long distance, long *outSize, String *outProblem)
{
    const WadLump &lump = directory.getLump(marker + distance);

    if (!seek(wad, lump.getPosition(), outProblem))
    {
        return FALSE;
    }
    *outSize = lump.getSize();
    return TRUE;
}

BOOLEAN DoomWadPersistence::importMapLumps(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                           String *outProblem)
{
    const long behavior = marker + DoomMapPersistence::BEHAVIOR_LUMP;
    long size;

    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        *outProblem = "DoomWadPersistence: no map at lump ";
        *outProblem += String::valueOf(marker);
        return FALSE;
    }
    if (behavior < directory.getLumpCount() && directory.getLump(behavior).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        *outProblem = "DoomWadPersistence: ";
        *outProblem += directory.getLump(marker).getName();
        *outProblem += " is a map of Hexen";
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

    PersistenceLabel *geometryLabel;
    PersistenceLabel *bspLabel;

    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::THINGS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importThings(wad, size, &things, outProblem))
    {
        return FALSE;
    }
    geometryLabel = wad.startLabel(GEOMETRY_TYPE, GEOMETRY);
    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::LINE_DEFS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importLineDefs(wad, size, &lines, outProblem) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SIDE_DEFS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importSideDefs(wad, size, &sides, outProblem) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::VERTEXES_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importVertices(wad, size, &vertices, outProblem) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SECTORS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importSectors(wad, size, &sectors, outProblem))
    {
        return FALSE;
    }
    wad.endLabel(geometryLabel);
    bspLabel = wad.startLabel(BSP_2D_TYPE, BSP_2D);
    if (!seekMapLump(wad, directory, marker, DoomMapPersistence::SEGS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importSegs(wad, size, &segs, outProblem) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::SUB_SECTORS_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importSubSectors(wad, size, &subSectors, outProblem) ||
        !seekMapLump(wad, directory, marker, DoomMapPersistence::NODES_LUMP, &size, outProblem) ||
        !DoomMapPersistence::importNodes(wad, size, &nodes, outProblem))
    {
        return FALSE;
    }
    wad.endLabel(bspLabel);
    return seekMapLump(wad, directory, marker, DoomMapPersistence::REJECT_LUMP, &size, outProblem) &&
           DoomMapPersistence::importReject(wad, size, sectors.size(), &reject, outProblem) &&
           seekMapLump(wad, directory, marker, DoomMapPersistence::BLOCK_MAP_LUMP, &size, outProblem) &&
           DoomMapPersistence::importBlockMap(wad, size, &blockMap, outProblem);
}
