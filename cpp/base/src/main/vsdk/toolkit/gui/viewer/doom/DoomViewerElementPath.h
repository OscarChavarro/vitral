#ifndef __DOOM_VIEWER_ELEMENT_PATH__
#define __DOOM_VIEWER_ELEMENT_PATH__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"

/**
The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence::importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |
| `wad.contents.<lump>`, with type `DoomColorMaps` | the first light map of the lump |
| `wad.contents.<lump>.colorMap[k]` | the light map k of the lump |
| `wad.contents.<lump>`, with type `DoomTextScreen` | the screen of text of the lump (ENDOOM) |
| `wad.contents.<lump>`, with type `DoomDemo` | the demo of the lump, playing (command -1) |
| `wad.contents.<lump>.commands`, with type `DoomTicCommand[]` | the demo of the lump, playing (command -1) |
| `wad.contents.<lump>.commands.command[k]` | the demo of the lump, stopped at its command k |
| `wad.contents.<map>.things`, with type `DoomMapThing[]` | all the things of the map (thing -1) |
| `wad.contents.<map>.things.thing[k]` | the thing k of the map |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color, one deeper than a light map selects the map, and one deeper than
a command of a demo selects the command, and one deeper than a thing (its
fields) selects the thing; any other path selects nothing.
lumpOf gives the lump of any path inside a lump, so that a viewer may keep
what it shows while the user selects other elements of the same lump.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.
C++ port notes: the segments are matched by hand, not with
`java::util::regex`, which the minimalistic kernel does not have; the
selections are new objects owned by the caller, and `textScreenOf` and
`lumpOf` give an empty string where Java gives null.
*/
class DoomViewerElementPath {
public:
    static constexpr const char* ROOT = "wad";

private:
    static constexpr const char* CONTENTS = "contents";
    static constexpr const char* PALETTES_TYPE = "RGBColorPalette[]";
    static constexpr const char* COLOR_MAPS_TYPE = "DoomColorMaps";
    static constexpr const char* TEXT_SCREEN_TYPE = "DoomTextScreen";
    static constexpr const char* DEMO_TYPE = "DoomDemo";
    static constexpr const char* COMMANDS = "commands";
    static constexpr const char* COMMANDS_TYPE = "DoomTicCommand[]";
    static constexpr const char* THINGS = "things";
    static constexpr const char* THINGS_TYPE = "DoomMapThing[]";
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

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, owned by the caller, or nullptr
    when it names no light map
    */
    static DoomViewerColorMapSelection* colorMapOf(
        const java::String& elementName, const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names, or an empty
    string when it names no screen
    */
    static java::String textScreenOf(const java::String& elementName,
                                     const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, owned by the caller, or nullptr when it
    names no demo
    */
    static DoomViewerDemoSelection* demoOf(const java::String& elementName,
                                           const java::String& type);

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, owned by the caller, or
    nullptr when it names no thing
    */
    static DoomViewerThingSelection* thingOf(const java::String& elementName,
                                             const java::String& type);

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>` or
    deeper), or an empty string for any other path
    */
    static java::String lumpOf(const java::String& elementName);

private:
    /**
    @return the segments of a path, separated by dots, the empty ones
    included (Java's `split("\\.", -1)`)
    */
    static java::ArrayList<java::String> split(const java::String& elementName);

    /**
    @return whether the segments name a lump: `wad.contents.<lump>` or deeper
    */
    static bool isInALump(const java::ArrayList<java::String>& segments);

    /**
    @return the index of a segment `<name>[<index>]` with 1 to
    MAXIMUM_DIGITS digits, or -1 when the segment is not one
    */
    static int indexOf(const java::String& segment, const char* name);
};

#endif
