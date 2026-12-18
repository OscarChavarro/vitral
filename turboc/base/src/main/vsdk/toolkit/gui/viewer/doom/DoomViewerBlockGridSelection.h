#ifndef __DOOM_VIEWER_BLOCK_GRID_SEL__
#define __DOOM_VIEWER_BLOCK_GRID_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
The BLOCKMAP of a map selected in a viewer of the WAD files of the Doom engine
(DoomViewerElementPath): the name of the lump of the map and what the user
selected in it: the whole grid (block and list -1), the offset of a block,
or a list of lines, and maybe one of its words.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerBlockGridSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerBlockGridSelection {
private:
    String lump;
    long block;
    long list;
    long word;

public:
    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inBlock the block of the selected offset, or -1
    @param inList the index of the selected list, in the order of the lump,
    or -1
    @param inWord the index of the selected word of the list, from its head,
    or -1
    */
    DoomViewerBlockGridSelection(const String& inLump, long inBlock,
                                 long inList, long inWord);

    const String& getLump() const;
    long getBlock() const;
    long getList() const;
    long getWord() const;
};

inline DoomViewerBlockGridSelection::DoomViewerBlockGridSelection(
    const String& inLump, long inBlock, long inList, long inWord)
    : lump(inLump), block(inBlock), list(inList), word(inWord)
{
}

inline const String& DoomViewerBlockGridSelection::getLump() const
{
    return lump;
}

inline long DoomViewerBlockGridSelection::getBlock() const
{
    return block;
}

inline long DoomViewerBlockGridSelection::getList() const
{
    return list;
}

inline long DoomViewerBlockGridSelection::getWord() const
{
    return word;
}

#endif
