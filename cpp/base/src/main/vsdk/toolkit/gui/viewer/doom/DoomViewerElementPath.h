#ifndef __DOOM_VIEWER_ELEMENT_PATH__
#define __DOOM_VIEWER_ELEMENT_PATH__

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
C++ port note: the segments are matched by hand, not with
`java::util::regex`, which the minimalistic kernel does not have.
*/
class DoomViewerElementPath {
public:
    static constexpr const char* ROOT = "wad";

private:
    static constexpr const char* CONTENTS = "contents";
    static constexpr const char* PALETTES_TYPE = "RGBColorPalette[]";
    static constexpr int MAXIMUM_DIGITS = 9;

public:
    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, owned by the caller, or nullptr
    when it names no palette
    */
    static DoomViewerPaletteSelection* paletteOf(
        const java::String& elementName, const java::String& type);

private:
    /**
    @return the index of a segment `<name>[<index>]` with 1 to
    MAXIMUM_DIGITS digits, or -1 when the segment is not one
    */
    static int indexOf(const java::String& segment, const char* name);
};

#endif
