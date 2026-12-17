#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"

#include "java/util/ArrayList.txx"

const char* const DoomViewerElementPath::ROOT = "wad";
const char* const DoomViewerElementPath::VERTEX_TYPE = "Vector2Di";
const char* const DoomViewerElementPath::LINE_TYPE = "DoomLine";
const char* const DoomViewerElementPath::LINE_SIDE_TYPE = "DoomLineSide";
const char* const DoomViewerElementPath::SECTOR_TYPE = "DoomSector";
const char* const DoomViewerElementPath::NODE_TYPE = "DoomBspNode";
const char* const DoomViewerElementPath::CONTENTS = "contents";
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
    if ( segments.size() != 3 || !isInsideALump(segments) ||
         !type.equals(TEXT_SCREEN_TYPE) ) {
        return String();
    }
    return segments.get(2);
}

DoomViewerDemoSelection* DoomViewerElementPath::demoOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    long command;

    split(elementName, &segments);
    if ( !isInsideALump(segments) ) {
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

    split(elementName, &segments);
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

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(VERTICES) ) {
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
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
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

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(LINES) ) {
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
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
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

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(LINE_SIDES) ) {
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
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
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

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(SECTORS) ) {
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
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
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

    split(elementName, &segments);
    if ( segments.size() < 4 || !isInsideALump(segments) ||
         !segments.get(3).equals(NODES) ) {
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
    String path(ROOT);

    path += ".";
    path += CONTENTS;
    path += ".";
    path += lump;
    path += ".";
    path += NODES;
    path += ".node[";
    path += String::valueOf(node);
    path += "]";
    return path;
}

String DoomViewerElementPath::lumpOf(const String& elementName)
{
    ArrayList<String> segments;

    split(elementName, &segments);
    if ( !isInsideALump(segments) ) {
        return String();
    }
    return segments.get(2);
}

void DoomViewerElementPath::split(const String& elementName,
                                  ArrayList<String>* outSegments)
{
    int start = 0;

    while ( TRUE ) {
        int dot = elementName.indexOf('.', start);
        if ( dot < 0 ) {
            outSegments->add(elementName.substring(start));
            break;
        }
        outSegments->add(elementName.substring(start, dot));
        start = dot + 1;
    }
}

BOOLEAN DoomViewerElementPath::isInsideALump(const ArrayList<String>& segments)
{
    return segments.size() >= 3 && segments.get(0).equals(ROOT) &&
           segments.get(1).equals(CONTENTS);
}

long DoomViewerElementPath::indexOf(const String& segment, const char* name)
{
    String prefix(name);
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
