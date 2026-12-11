#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"

#include "java/util/ArrayList.txx"

const char* const DoomViewerElementPath::ROOT = "wad";
const char* const DoomViewerElementPath::CONTENTS = "contents";
const char* const DoomViewerElementPath::PALETTES_TYPE = "RGBColorPalette[]";

DoomViewerPaletteSelection* DoomViewerElementPath::paletteOf(
    const String& elementName, const String& type)
{
    ArrayList<String> segments;
    int start = 0;
    long palette;
    long color;

    while ( TRUE ) {
        int dot = elementName.indexOf('.', start);
        if ( dot < 0 ) {
            segments.add(elementName.substring(start));
            break;
        }
        segments.add(elementName.substring(start, dot));
        start = dot + 1;
    }
    if ( segments.size() < 3 || !segments.get(0).equals(ROOT) ||
         !segments.get(1).equals(CONTENTS) ) {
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
