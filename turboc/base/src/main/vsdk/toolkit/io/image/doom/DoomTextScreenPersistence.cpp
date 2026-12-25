#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblemRef`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
DoomTextScreen *DoomTextScreenPersistence::importTextScreen(PersistenceElement &in, long length,
                                                            String *outProblemRef)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomTextScreenPersistence", "vsdk.toolkit.media.doom.DoomTextScreen",
                             "textScreen", &problem);
    long i;

    if (lump.size() < SIZE)
    {
        lump.fail("shorter than a screen");
    }
    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return NULL;
    }

    ArrayList<unsigned char> cells;
    for (i = 0; i < SIZE; i++)
    {
        cells.add(((unsigned char)(lump.readUnsignedByte(i))));
    }
    return new DoomTextScreen(cells);
}
