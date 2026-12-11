#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"

#include "java/util/ArrayList.txx"

constexpr const char* DoomViewerElementPath::ROOT;
constexpr const char* DoomViewerElementPath::CONTENTS;
constexpr const char* DoomViewerElementPath::PALETTES_TYPE;
constexpr int DoomViewerElementPath::MAXIMUM_DIGITS;

DoomViewerPaletteSelection* DoomViewerElementPath::paletteOf(
    const java::String& elementName, const java::String& type)
{
    java::ArrayList<java::String> segments;
    int start = 0;
    while ( true ) {
        int dot = elementName.indexOf('.', start);
        segments.add(dot < 0 ? elementName.substring(start) :
            elementName.substring(start, dot));
        if ( dot < 0 ) {
            break;
        }
        start = dot + 1;
    }
    if ( segments.size() < 3 || !segments.get(0).equals(ROOT) ||
         !segments.get(1).equals(CONTENTS) ) {
        return nullptr;
    }
    const java::String& lump = segments.get(2);
    if ( segments.size() == 3 ) {
        return type.equals(PALETTES_TYPE) ?
            new DoomViewerPaletteSelection(lump, 0, -1) : nullptr;
    }
    const int palette = indexOf(segments.get(3), "palette");
    if ( palette < 0 ) {
        return nullptr;
    }
    if ( segments.size() == 4 ) {
        return new DoomViewerPaletteSelection(lump, palette, -1);
    }
    const int color = indexOf(segments.get(4), "color");
    if ( color < 0 ) {
        return nullptr;
    }
    return new DoomViewerPaletteSelection(lump, palette, color);
}

int DoomViewerElementPath::indexOf(const java::String& segment,
                                   const char* name)
{
    const java::String prefix = java::String(name) + "[";
    const int digits = segment.length() - prefix.length() - 1;
    if ( !segment.startsWith(prefix.c_str()) ||
         segment.charAt(segment.length() - 1) != ']' ||
         digits < 1 || digits > MAXIMUM_DIGITS ) {
        return -1;
    }
    int index = 0;
    for ( int i = 0; i < digits; i++ ) {
        const char c = segment.charAt(prefix.length() + i);
        if ( c < '0' || c > '9' ) {
            return -1;
        }
        index = index * 10 + (c - '0');
    }
    return index;
}
