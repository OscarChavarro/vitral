#ifndef __VSDK_DOOM_DEMO_PERSIST__
#define __VSDK_DOOM_DEMO_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

class DoomDemo;
class PersistenceElement;

/**
Reads the demos of the Doom engine (the DEMO* lumps, the .lmp files), as
G_DoPlayDemo and G_ReadDemoTiccmd read them. From Doom 1.4 the header has the
version, the skill, the episode, the map, deathmatch, respawn, fast, no
monsters, the player of the view and whether each of the 4 players plays;
before it, only the skill, the episode, the map and the players. Then each
tic has a command for each player that plays: the move forward and sideways
(signed bytes), the turn (the high byte of 16 bits, or the 16 bits with
DoomDemo::LONG_TICS_VERSION) and the buttons, until the byte END_MARKER.

As the reader reads each byte once, the number of commands follows from the
length of the lump, which in a demo of the engine ends with the END_MARKER: a
command that starts with the END_MARKER ends the demo there. What is out of
the reach of this reader is skipped: the bytes after the END_MARKER, and
every byte after the version of a demo of another engine.

C++ port note: without exceptions (Turbo C++ 3.0), each operation returns
NULL or FALSE and writes the message of the IOException of the cpp port in
`outProblem` when it fails.
*/
class DoomDemoPersistence
{
  public:
    enum { END_MARKER = 0x80 };
    /// The first byte of the demos before Doom 1.4 is the skill, from 0 to this one
    enum { LAST_OLD_SKILL = 4 };
    /// The version of Doom 1.4, the first one that the demos keep
    enum { FIRST_VERSION = 104 };
    /// The bytes of the header before the players, from Doom 1.4 and before it
    enum { HEADER_SIZE = 9 };
    enum { OLD_HEADER_SIZE = 3 };

  private:
    /// BORROW: string constant; never deleted.
    static const char *const DEMO_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const PLAYERS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const COMMANDS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const COMMAND_TYPE;

    DoomDemoPersistence();

  public:
    /**
    The demo of the next length bytes (owned by the caller), or NULL when its
    version is not one of the Doom engine (from FIRST_VERSION to
    DoomDemo::LONG_TICS_VERSION, or a demo before Doom 1.4). Throws
    java::IOException when the lump can not be read, nobody plays or it does
    not end with the END_MARKER.
    C++ port note: NULL too when it fails, with the problem in `outProblemRef`,
    which stays empty for the demo of another engine
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomDemo *importDemo(PersistenceElement &in, long length, String *outProblemRef);

  private:
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomDemo *importFields(PersistenceElement &in, long length, String *outProblemRef);
    /// BORROW: `outPlayingRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importPlayers(PersistenceElement &in, BOOLEAN *outPlayingRef, String *outProblemRef);
    /// BORROW: `playingRef`: valid during the call; never deleted here.
    static long countOf(const BOOLEAN *playingRef);
    static long commandSize(BOOLEAN longTics);
    static long ticsOf(long remaining, long players, BOOLEAN longTics);
    /// BORROW: `outEndedRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN endedAtTheMarker(long remaining, long commandCount, long players, BOOLEAN longTics,
                                    BOOLEAN *outEndedRef, String *outProblemRef);
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN skipTheRest(PersistenceElement &in, long count, String *outProblemRef);
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN checkEndMarker(int endMarker, String *outProblemRef);
    static long restAfterTheEnd(long remaining, long commandCount, BOOLEAN longTics);
    /// BORROW: `outCommandsRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importCommands(PersistenceElement &in, long remaining, long players, BOOLEAN longTics,
                                  ArrayList<DoomTicCommand> *outCommandsRef, String *outProblemRef);
    /**
    C++ port note: TRUE when a read succeeded; else FALSE, with the problem
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN read(int status, String *outProblemRef);
};

#endif
