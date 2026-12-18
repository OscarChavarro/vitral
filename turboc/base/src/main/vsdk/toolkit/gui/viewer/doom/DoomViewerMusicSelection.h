#ifndef __DOOM_VIEWER_MUSIC_SELECTION__
#define __DOOM_VIEWER_MUSIC_SELECTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A music selected in a viewer of the WAD files of the Doom engine, and maybe
one of its events (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerMusicSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerMusicSelection {
private:
    String path;
    String lump;
    long event;

public:
    /**
    @param inPath the element path of the lump, with its index when two lumps
    of the folder have the same name
    @param inLump the name of the lump, such as "D_E1M1"
    @param inEvent the index of the selected event among the events of the
    lump, or -1 when none is selected
    */
    DoomViewerMusicSelection(const String& inPath,
                             const String& inLump, long inEvent);

    const String& getPath() const;
    const String& getLump() const;
    long getEvent() const;
};

inline DoomViewerMusicSelection::DoomViewerMusicSelection(
    const String& inPath, const String& inLump, long inEvent)
    : path(inPath), lump(inLump), event(inEvent)
{
}

inline const String& DoomViewerMusicSelection::getPath() const
{
    return path;
}

inline const String& DoomViewerMusicSelection::getLump() const
{
    return lump;
}

inline long DoomViewerMusicSelection::getEvent() const
{
    return event;
}

#endif
