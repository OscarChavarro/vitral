#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"

#include "java/util/ArrayList.txx"

const char* const DoomViewerElementPath::ROOT = "wad";
const char* const DoomViewerElementPath::VERTEX_TYPE = "Vector2Di";
const char* const DoomViewerElementPath::LINE_TYPE = "DoomLine";
const char* const DoomViewerElementPath::LINE_SIDE_TYPE = "DoomLineSide";
const char* const DoomViewerElementPath::SECTOR_TYPE = "DoomSector";
const char* const DoomViewerElementPath::NODE_TYPE = "DoomBspNode";
const char* const DoomViewerElementPath::LEAF_TYPE = "DoomBspLeaf";
const char* const DoomViewerElementPath::LINE_SEGMENT_TYPE = "DoomBspLineSegment";
const char* const DoomViewerElementPath::MUSIC_EVENT_TYPE = "MidiEvent";
const char* const DoomViewerElementPath::INSTRUMENT_TYPE = "FmInstrument";
const char* const DoomViewerElementPath::CONTENTS = "contents";
const char* const DoomViewerElementPath::LEVELS = "Levels";
const char* const DoomViewerElementPath::FLAT_TEXTURES = "FlatTextures";
const char* const DoomViewerElementPath::WALL_TEXTURES = "WallTextures";
const char* const DoomViewerElementPath::SPRITES = "Sprites";
const char* const DoomViewerElementPath::HUD = "HUD";
const char* const DoomViewerElementPath::GUI = "GUI";
const char* const DoomViewerElementPath::FONT = "FONT";
const char* const DoomViewerElementPath::PATCHES = "Patches";
const char* const DoomViewerElementPath::TEXTURES = "textures";
const char* const DoomViewerElementPath::TEXTURE_OFFSETS = "offsets";
const char* const DoomViewerElementPath::TEXTURE_PATCHES = "patches";
const char* const DoomViewerElementPath::DEMOS = "Demos";
const char* const DoomViewerElementPath::SOUNDS = "Sounds";
const char* const DoomViewerElementPath::MIDI = "MIDI";
const char* const DoomViewerElementPath::MUSIC_TRACK = "track";
const char* const DoomViewerElementPath::INSTRUMENT_BANK = "GENMIDI";
const char* const DoomViewerElementPath::INSTRUMENTS = "instruments";
const char* const DoomViewerElementPath::INSTRUMENT_NAMES = "names";
const char* const DoomViewerElementPath::VOICES = "voices";
const char* const DoomViewerElementPath::MODULATOR = "modulator";
const char* const DoomViewerElementPath::CARRIER = "carrier";
const char* const DoomViewerElementPath::FEEDBACK = "feedback";
const char* const DoomViewerElementPath::NOTE_OFFSET = "noteOffset";
const char* const DoomViewerElementPath::GEOMETRY = "Geometry";
const char* const DoomViewerElementPath::BSP_2D = "Bsp2D";
const char* const DoomViewerElementPath::PALETTES_TYPE = "RGBColorPalette[]";
const char* const DoomViewerElementPath::COLOR_MAPS_TYPE = "DoomColorMaps";
const char* const DoomViewerElementPath::TEXT_SCREEN_TYPE = "DoomTextScreen";
const char* const DoomViewerElementPath::DEMO_TYPE = "DoomDemo";
const char* const DoomViewerElementPath::COMMANDS = "commands";
const char* const DoomViewerElementPath::COMMANDS_TYPE = "DoomTicCommand[]";
const char* const DoomViewerElementPath::THINGS = "things";
const char* const DoomViewerElementPath::THINGS_TYPE = "DoomMapThing[]";
const char* const DoomViewerElementPath::VERTICES = "vertices";
const char* const DoomViewerElementPath::VERTICES_TYPE = "Vector2Di[]";
const char* const DoomViewerElementPath::LINES = "lineDefs";
const char* const DoomViewerElementPath::LINES_TYPE = "DoomLine[]";
const char* const DoomViewerElementPath::LINE_SIDES = "sideDefs";
const char* const DoomViewerElementPath::LINE_SIDES_TYPE = "DoomLineSide[]";
const char* const DoomViewerElementPath::SECTORS = "sectors";
const char* const DoomViewerElementPath::SECTORS_TYPE = "DoomSector[]";
const char* const DoomViewerElementPath::NODES = "nodes";
const char* const DoomViewerElementPath::NODES_TYPE = "DoomBspNode[]";
const char* const DoomViewerElementPath::LINE_SEGMENTS = "segs";
const char* const DoomViewerElementPath::LINE_SEGMENTS_TYPE = "DoomBspLineSegment[]";
const char* const DoomViewerElementPath::LEAVES = "subSectors";
const char* const DoomViewerElementPath::LEAVES_TYPE = "DoomBspLeaf[]";
const char* const DoomViewerElementPath::REJECT = "reject";
const char* const DoomViewerElementPath::REJECT_TYPE = "DoomSectorReachRejectionTable";
const char* const DoomViewerElementPath::BLOCK_MAP = "blockMap";
const char* const DoomViewerElementPath::BLOCK_MAP_TYPE = "DoomLineBlockGrid";
const char* const DoomViewerElementPath::BLOCK_MAP_HEADER = "header";
const char* const DoomViewerElementPath::BLOCK_MAP_OFFSETS = "offsets";
const char* const DoomViewerElementPath::BLOCK_MAP_LISTS = "lists";

DoomViewerPaletteSelection* DoomViewerElementPath::paletteOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long palette;
    long color;

    split(elementName, &segments);
    if ( !isInsideALump(segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        if ( !type.equals(PALETTES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerPaletteSelection(lump, 0, -1);
    }
    palette = indexOf(segments.get(3), "palette");
    if ( palette < 0 ) {
        return NULL;
    }
    if ( segments.size() == 4 ) {
        return new DoomViewerPaletteSelection(lump, palette, -1);
    }
    color = indexOf(segments.get(4), "color");
    if ( color < 0 ) {
        return NULL;
    }
    return new DoomViewerPaletteSelection(lump, palette, color);
}

DoomViewerColorMapSelection* DoomViewerElementPath::colorMapOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long map;

    split(elementName, &segments);
    if ( !isInsideALump(segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        if ( !type.equals(COLOR_MAPS_TYPE) ) {
            return NULL;
        }
        return new DoomViewerColorMapSelection(lump, 0);
    }
    map = indexOf(segments.get(3), "colorMap");
    if ( map < 0 ) {
        return NULL;
    }
    return new DoomViewerColorMapSelection(lump, map);
}

String DoomViewerElementPath::textScreenOf(const String& elementName,
                                           const String& type)
{
    ArrayList<String> segments;

    split(elementName, &segments);
    if ( segments.size() != 4 || !isInsideALump(segments) ||
         !segments.get(2).equals(GUI) || !type.equals(TEXT_SCREEN_TYPE) ) {
        return String();
    }
    return segments.get(3);
}

String DoomViewerElementPath::textureLumpOf(const String& elementName)
{
    ArrayList<String> segments;

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         (!segments.get(2).equals(FLAT_TEXTURES) &&
          !segments.get(2).equals(WALL_TEXTURES) &&
          !segments.get(2).equals(SPRITES) &&
          !segments.get(2).equals(HUD) && !segments.get(2).equals(GUI) &&
          !segments.get(2).equals(FONT)) ) {
        return String();
    }
    return segments.get(3);
}

DoomViewerTextureSelection* DoomViewerElementPath::textureOf(
    const String& elementName)
{
    ArrayList<String> segments;
    long offset;
    long texture;
    long patch = -1;

    folderSegmentsOf(elementName, PATCHES, &segments);
    if ( segments.size() < 3 || (!segments.get(2).equals("TEXTURE1") &&
                                 !segments.get(2).equals("TEXTURE2")) ) {
        return NULL;
    }
    if ( segments.size() < 5 ) {
        return new DoomViewerTextureSelection(segments.get(2), 0, -1);
    }
    offset = indexOf(segments.get(4), "offset");
    if ( segments.get(3).equals(TEXTURE_OFFSETS) && offset >= 0 ) {
        return new DoomViewerTextureSelection(segments.get(2), offset, -1);
    }
    texture = indexOf(segments.get(4), "texture");
    if ( !segments.get(3).equals(TEXTURES) || texture < 0 ) {
        return NULL;
    }
    if ( segments.size() > 6 && segments.get(5).equals(TEXTURE_PATCHES) ) {
        patch = indexOf(segments.get(6), "patch");
    }
    return new DoomViewerTextureSelection(segments.get(2), texture, patch);
}

String DoomViewerElementPath::soundOf(const String& elementName)
{
    ArrayList<String> segments;

    folderSegmentsOf(elementName, SOUNDS, &segments);
    if ( segments.isEmpty() ) {
        return String();
    }
    return withoutIndex(segments.get(2));
}

DoomViewerMusicSelection* DoomViewerElementPath::musicOf(
    const String& elementName)
{
    ArrayList<String> segments;
    String path(ROOT);
    long event = -1;

    folderSegmentsOf(elementName, MIDI, &segments);
    if ( segments.isEmpty() ) {
        return NULL;
    }
    path += ".";
    path += CONTENTS;
    path += ".";
    path += MIDI;
    path += ".";
    path += segments.get(2);
    if ( segments.size() > 4 && segments.get(3).equals(MUSIC_TRACK) ) {
        event = indexOf(segments.get(4), "event");
    }
    return new DoomViewerMusicSelection(path, withoutIndex(segments.get(2)),
                                        event);
}

String DoomViewerElementPath::pathOfMusicEvent(const String& musicPath,
                                               long event)
{
    String path(musicPath);

    path += ".";
    path += MUSIC_TRACK;
    path += ".event[";
    path += String::valueOf(event);
    path += "]";
    return path;
}

DoomViewerInstrumentSelection* DoomViewerElementPath::instrumentOf(
    const String& elementName)
{
    ArrayList<String> segments;
    long instrument;

    split(elementName, &segments);
    if ( !isInsideALump(segments) || !segments.get(2).equals(INSTRUMENT_BANK) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() < 5 ) {
        return new DoomViewerInstrumentSelection(
            lump, -1, FmInstrumentPart::ofInstrument());
    }
    instrument = indexOf(segments.get(4), "instrumentName");
    if ( segments.get(3).equals(INSTRUMENT_NAMES) && instrument >= 0 ) {
        return new DoomViewerInstrumentSelection(
            lump, (int)instrument, FmInstrumentPart::ofInstrument());
    }
    instrument = indexOf(segments.get(4), "instrument");
    if ( !segments.get(3).equals(INSTRUMENTS) || instrument < 0 ) {
        return new DoomViewerInstrumentSelection(
            lump, -1, FmInstrumentPart::ofInstrument());
    }
    return new DoomViewerInstrumentSelection(lump, (int)instrument,
                                             instrumentPartOf(segments));
}

FmInstrumentPart DoomViewerElementPath::instrumentPartOf(
    const ArrayList<String>& segments)
{
    int index;
    int field = FmInstrumentPart::NONE;
    String section;

    if ( segments.size() < 7 || !segments.get(5).equals(VOICES) ) {
        return FmInstrumentPart::ofInstrument();
    }
    index = (int)indexOf(segments.get(6), "voice");
    if ( index < 0 || index > 1 ) {
        return FmInstrumentPart::ofInstrument();
    }
    if ( segments.size() > 7 ) {
        section = segments.get(7);
    }
    if ( segments.size() > 8 ) {
        field = FmInstrumentPart::findField(segments.get(8));
    }
    if ( section.equals(MODULATOR) ) {
        return FmInstrumentPart(FmInstrumentSection::MODULATOR, index, field);
    }
    if ( section.equals(CARRIER) ) {
        return FmInstrumentPart(FmInstrumentSection::CARRIER, index, field);
    }
    if ( section.equals(FEEDBACK) ) {
        return FmInstrumentPart(FmInstrumentSection::FEEDBACK, index,
                                FmInstrumentPart::NONE);
    }
    if ( section.equals(NOTE_OFFSET) ) {
        return FmInstrumentPart(FmInstrumentSection::KEY_OFFSET, index,
                                FmInstrumentPart::NONE);
    }
    return FmInstrumentPart(FmInstrumentSection::VOICE, index,
                            FmInstrumentPart::NONE);
}

String DoomViewerElementPath::pathOfInstrument(
    const String& lump, long instrument, const FmInstrumentPart& part)
{
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
    path += ".";
    path += INSTRUMENTS;
    path += ".instrument[";
    path += String::valueOf(instrument);
    path += "]";
    if ( part.getSection() == FmInstrumentSection::INSTRUMENT ) {
        return path;
    }
    path += ".";
    path += VOICES;
    path += ".voice[";
    path += String::valueOf(part.getVoice());
    path += "]";
    switch ( part.getSection() ) {
      case FmInstrumentSection::MODULATOR:
        path += ".";
        path += MODULATOR;
        break;
      case FmInstrumentSection::CARRIER:
        path += ".";
        path += CARRIER;
        break;
      case FmInstrumentSection::FEEDBACK:
        path += ".";
        path += FEEDBACK;
        return path;
      case FmInstrumentSection::KEY_OFFSET:
        path += ".";
        path += NOTE_OFFSET;
        return path;
      default:
        return path;
    }
    if ( part.getField() != FmInstrumentPart::NONE ) {
        path += ".";
        path += FmInstrumentPart::getFieldName(part.getField());
    }
    return path;
}

String DoomViewerElementPath::sectorReachRejectionOf(const String& elementName,
                                                     const String& type)
{
    ArrayList<String> segments;

    mapSegmentsOf(elementName, &segments);
    if ( segments.size() != 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(REJECT) || !type.equals(REJECT_TYPE) ) {
        return String();
    }
    return segments.get(2);
}

DoomViewerBlockGridSelection* DoomViewerElementPath::blockGridOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long offset;
    long list;
    long word = -1;

    mapSegmentsOf(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(BLOCK_MAP) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(BLOCK_MAP_TYPE) ) {
            return NULL;
        }
        return new DoomViewerBlockGridSelection(lump, -1, -1, -1);
    }
    const String& part = segments.get(4);
    if ( part.equals(BLOCK_MAP_HEADER) ||
         (segments.size() == 5 && (part.equals(BLOCK_MAP_OFFSETS) ||
                                   part.equals(BLOCK_MAP_LISTS))) ) {
        return new DoomViewerBlockGridSelection(lump, -1, -1, -1);
    }
    if ( part.equals(BLOCK_MAP_OFFSETS) ) {
        offset = indexOf(segments.get(5), "offset");
        if ( offset < 0 ) {
            return NULL;
        }
        return new DoomViewerBlockGridSelection(lump, offset, -1, -1);
    }
    if ( !part.equals(BLOCK_MAP_LISTS) ) {
        return NULL;
    }
    list = indexOf(segments.get(5), "list");
    if ( list < 0 ) {
        return NULL;
    }
    if ( segments.size() > 6 ) {
        word = indexOf(segments.get(6), "line");
        if ( word < 0 ) {
            return NULL;
        }
    }
    return new DoomViewerBlockGridSelection(lump, -1, list, word);
}

DoomViewerDemoSelection* DoomViewerElementPath::demoOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long command;

    folderSegmentsOf(elementName, DEMOS, &segments);
    if ( segments.isEmpty() ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        if ( !type.equals(DEMO_TYPE) ) {
            return NULL;
        }
        return new DoomViewerDemoSelection(lump, -1);
    }
    if ( segments.size() == 4 ) {
        if ( !segments.get(3).equals(COMMANDS) || !type.equals(COMMANDS_TYPE) ) {
            return NULL;
        }
        return new DoomViewerDemoSelection(lump, -1);
    }
    if ( segments.size() < 5 || !segments.get(3).equals(COMMANDS) ) {
        return NULL;
    }
    command = indexOf(segments.get(4), "command");
    if ( command < 0 ) {
        return NULL;
    }
    return new DoomViewerDemoSelection(lump, command);
}

DoomViewerThingSelection* DoomViewerElementPath::thingOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long thing;

    mapSegmentsOf(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(THINGS) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(THINGS_TYPE) ) {
            return NULL;
        }
        return new DoomViewerThingSelection(lump, -1);
    }
    thing = indexOf(segments.get(4), "thing");
    if ( thing < 0 ) {
        return NULL;
    }
    return new DoomViewerThingSelection(lump, thing);
}

DoomViewerVertexSelection* DoomViewerElementPath::vertexOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long vertex;

    if ( !segmentsOfGroupedArray(elementName, GEOMETRY, VERTICES, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(VERTICES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerVertexSelection(lump, -1);
    }
    vertex = indexOf(segments.get(4), "vertex");
    if ( vertex < 0 ) {
        return NULL;
    }
    return new DoomViewerVertexSelection(lump, vertex);
}

String DoomViewerElementPath::pathOfVertex(const String& lump, long vertex)
{
    String path = mapPathOf(lump);

    path += ".";
    path += GEOMETRY;
    path += ".";
    path += VERTICES;
    path += ".vertex[";
    path += String::valueOf(vertex);
    path += "]";
    return path;
}

DoomViewerLineSelection* DoomViewerElementPath::lineOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long line;

    if ( !segmentsOfGroupedArray(elementName, GEOMETRY, LINES, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(LINES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerLineSelection(lump, -1);
    }
    line = indexOf(segments.get(4), "lineDef");
    if ( line < 0 ) {
        return NULL;
    }
    return new DoomViewerLineSelection(lump, line);
}

String DoomViewerElementPath::pathOfLine(const String& lump, long line)
{
    String path = mapPathOf(lump);

    path += ".";
    path += GEOMETRY;
    path += ".";
    path += LINES;
    path += ".lineDef[";
    path += String::valueOf(line);
    path += "]";
    return path;
}

DoomViewerLineSideSelection* DoomViewerElementPath::lineSideOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long side;

    if ( !segmentsOfGroupedArray(elementName, GEOMETRY, LINE_SIDES, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(LINE_SIDES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerLineSideSelection(lump, -1);
    }
    side = indexOf(segments.get(4), "sideDef");
    if ( side < 0 ) {
        return NULL;
    }
    return new DoomViewerLineSideSelection(lump, side);
}

String DoomViewerElementPath::pathOfLineSide(const String& lump, long lineSide)
{
    String path = mapPathOf(lump);

    path += ".";
    path += GEOMETRY;
    path += ".";
    path += LINE_SIDES;
    path += ".sideDef[";
    path += String::valueOf(lineSide);
    path += "]";
    return path;
}

DoomViewerSectorSelection* DoomViewerElementPath::sectorOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long sector;

    if ( !segmentsOfGroupedArray(elementName, GEOMETRY, SECTORS, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(SECTORS_TYPE) ) {
            return NULL;
        }
        return new DoomViewerSectorSelection(lump, -1);
    }
    sector = indexOf(segments.get(4), "sector");
    if ( sector < 0 ) {
        return NULL;
    }
    return new DoomViewerSectorSelection(lump, sector);
}

String DoomViewerElementPath::pathOfSector(const String& lump, long sector)
{
    String path = mapPathOf(lump);

    path += ".";
    path += GEOMETRY;
    path += ".";
    path += SECTORS;
    path += ".sector[";
    path += String::valueOf(sector);
    path += "]";
    return path;
}

DoomViewerNodeSelection* DoomViewerElementPath::nodeOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long node;

    if ( !segmentsOfGroupedArray(elementName, BSP_2D, NODES, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(NODES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerNodeSelection(lump, -1);
    }
    node = indexOf(segments.get(4), "node");
    if ( node < 0 ) {
        return NULL;
    }
    return new DoomViewerNodeSelection(lump, node);
}

String DoomViewerElementPath::pathOfNode(const String& lump, long node)
{
    String path = mapPathOf(lump);

    path += ".";
    path += BSP_2D;
    path += ".";
    path += NODES;
    path += ".node[";
    path += String::valueOf(node);
    path += "]";
    return path;
}

DoomViewerLineSegmentSelection* DoomViewerElementPath::lineSegmentOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long lineSegment;

    if ( !segmentsOfGroupedArray(elementName, BSP_2D, LINE_SEGMENTS, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(LINE_SEGMENTS_TYPE) ) {
            return NULL;
        }
        return new DoomViewerLineSegmentSelection(lump, -1);
    }
    lineSegment = indexOf(segments.get(4), "seg");
    if ( lineSegment < 0 ) {
        return NULL;
    }
    return new DoomViewerLineSegmentSelection(lump, lineSegment);
}

String DoomViewerElementPath::pathOfLineSegment(const String& lump, long lineSegment)
{
    String path = mapPathOf(lump);

    path += ".";
    path += BSP_2D;
    path += ".";
    path += LINE_SEGMENTS;
    path += ".seg[";
    path += String::valueOf(lineSegment);
    path += "]";
    return path;
}

DoomViewerLeafSelection* DoomViewerElementPath::leafOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long leaf;

    if ( !segmentsOfGroupedArray(elementName, BSP_2D, LEAVES, &segments) ) {
        return NULL;
    }
    const String& lump = segments.get(2);
    if ( segments.size() == 4 ) {
        if ( !type.equals(LEAVES_TYPE) ) {
            return NULL;
        }
        return new DoomViewerLeafSelection(lump, -1);
    }
    leaf = indexOf(segments.get(4), "subSector");
    if ( leaf < 0 ) {
        return NULL;
    }
    return new DoomViewerLeafSelection(lump, leaf);
}

String DoomViewerElementPath::pathOfLeaf(const String& lump, long leaf)
{
    String path = mapPathOf(lump);

    path += ".";
    path += BSP_2D;
    path += ".";
    path += LEAVES;
    path += ".subSector[";
    path += String::valueOf(leaf);
    path += "]";
    return path;
}

String DoomViewerElementPath::lumpOf(const String& elementName)
{
    ArrayList<String> segments;

    segmentsOf(elementName, &segments);
    if ( !isInsideALump(segments) || isFolder(segments.get(2)) ) {
        return String();
    }
    return segments.get(2);
}

String DoomViewerElementPath::mapPathOf(const String& lump)
{
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += LEVELS;
    path += ".";
    path += lump;
    return path;
}

BOOLEAN DoomViewerElementPath::isFolder(const String& segment)
{
    return segment.equals(LEVELS) || segment.equals(FLAT_TEXTURES) ||
           segment.equals(WALL_TEXTURES) || segment.equals(SPRITES) ||
           segment.equals(HUD) || segment.equals(GUI) ||
           segment.equals(FONT) || segment.equals(PATCHES) ||
           segment.equals(DEMOS) || segment.equals(SOUNDS) ||
           segment.equals(MIDI);
}

void DoomViewerElementPath::segmentsOf(const String& elementName,
                                       ArrayList<String>* outSegmentsRef)
{
    ArrayList<String> segments;

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !isFolder(segments.get(2)) ) {
        outSegmentsRef->addAll(segments);
        return;
    }
    withoutSegment(segments, 2, outSegmentsRef);
}

void DoomViewerElementPath::mapSegmentsOf(const String& elementName,
                                          ArrayList<String>* outSegmentsRef)
{
    folderSegmentsOf(elementName, LEVELS, outSegmentsRef);
}

void DoomViewerElementPath::folderSegmentsOf(const String& elementName,
                                             const char* folderRef,
                                             ArrayList<String>* outSegmentsRef)
{
    ArrayList<String> segments;

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(2).equals(folderRef) ) {
        return;
    }
    withoutSegment(segments, 2, outSegmentsRef);
}

String DoomViewerElementPath::withoutIndex(const String& segment)
{
    const int bracket = segment.indexOf('[');
    String name;

    if ( bracket <= 0 ) {
        return segment;
    }
    name = segment.substring(0, bracket);
    if ( indexOf(segment, name.c_str()) < 0 ) {
        return segment;
    }
    return name;
}

void DoomViewerElementPath::withoutSegment(const ArrayList<String>& segments,
                                           long index,
                                           ArrayList<String>* outSegmentsRef)
{
    long i;

    for ( i = 0; i < segments.size(); i++ ) {
        if ( i != index ) {
            outSegmentsRef->add(segments.get(i));
        }
    }
}

void DoomViewerElementPath::split(const String& elementName,
                                  ArrayList<String>* outSegmentsRef)
{
    int start = 0;

    while ( TRUE ) {
        int dot = elementName.indexOf('.', start);
        if ( dot < 0 ) {
            outSegmentsRef->add(elementName.substring(start));
            break;
        }
        outSegmentsRef->add(elementName.substring(start, dot));
        start = dot + 1;
    }
}

BOOLEAN DoomViewerElementPath::isInsideALump(const ArrayList<String>& segments)
{
    return segments.size() >= 3 && segments.get(0).equals(ROOT) &&
           segments.get(1).equals(CONTENTS);
}

BOOLEAN DoomViewerElementPath::segmentsOfGroupedArray(
    const String& elementName, const char* groupRef, const char* arrayRef,
    ArrayList<String>* outSegmentsRef)
{
    ArrayList<String> segments;

    mapSegmentsOf(elementName, &segments);
    if ( segments.size() < 5 || !segments.get(3).equals(groupRef) ||
         !segments.get(4).equals(arrayRef) ) {
        return FALSE;
    }
    withoutSegment(segments, 3, outSegmentsRef);
    return TRUE;
}

long DoomViewerElementPath::indexOf(const String& segment, const char* nameRef)
{
    String prefix(nameRef);
    long index = 0;
    int digits;
    int i;

    prefix += "[";
    digits = segment.length() - prefix.length() - 1;
    if ( !segment.startsWith(prefix.c_str()) ||
         segment.charAt(segment.length() - 1) != ']' ||
         digits < 1 || digits > MAXIMUM_DIGITS ) {
        return -1;
    }
    for ( i = 0; i < digits; i++ ) {
        const char c = segment.charAt(prefix.length() + i);
        if ( c < '0' || c > '9' ) {
            return -1;
        }
        index = index * 10 + (c - '0');
    }
    return index;
}
