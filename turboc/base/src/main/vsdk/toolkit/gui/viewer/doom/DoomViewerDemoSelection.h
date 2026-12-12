#ifndef __DOOM_VIEWER_DEMO_SEL__
#define __DOOM_VIEWER_DEMO_SEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A demo selected in a viewer of the WAD files of the Doom engine: the name of
its lump and the command the user selected in it (DoomViewerElementPath).

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerDemoSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerDemoSelection {
private:
    String lump;
    long command;

public:
    /**
    @param inLump the name of the lump of the demo, such as "DEMO1"
    @param inCommand the index of the selected command among the commands of
    the demo, or -1 when the demo is selected as a whole
    */
    DoomViewerDemoSelection(const String& inLump, long inCommand);

    const String& getLump() const;
    long getCommand() const;
};

inline DoomViewerDemoSelection::DoomViewerDemoSelection(
    const String& inLump, long inCommand)
    : lump(inLump), command(inCommand)
{
}

inline const String& DoomViewerDemoSelection::getLump() const
{
    return lump;
}

inline long DoomViewerDemoSelection::getCommand() const
{
    return command;
}

#endif
