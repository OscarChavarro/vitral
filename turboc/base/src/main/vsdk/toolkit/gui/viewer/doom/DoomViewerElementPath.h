#ifndef __DOOM_VIEWER_ELEMENT_PATH__
#define __DOOM_VIEWER_ELEMENT_PATH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"

/**
The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence::importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color; any other path selects nothing.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.
C++ port note: the segments are matched by hand, not with a regular
expression, as in the cpp port.
*/
class DoomViewerElementPath {
public:
    static const char* const ROOT;

private:
    static const char* const CONTENTS;
    static const char* const PALETTES_TYPE;
    enum { MAXIMUM_DIGITS = 9 };

public:
    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, owned by the caller, or NULL when it
    names no palette
    */
    static DoomViewerPaletteSelection* paletteOf(const String& elementName,
                                                 const String& type);

private:
    /**
    @return the index of a segment `<name>[<index>]` with 1 to
    MAXIMUM_DIGITS digits, or -1 when the segment is not one
    */
    static long indexOf(const String& segment, const char* name);
};

#endif
