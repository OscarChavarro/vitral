#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"

const char *const DoomDemoPersistence::DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
const char *const DoomDemoPersistence::PLAYERS_TYPE = "boolean[]";
const char *const DoomDemoPersistence::COMMANDS_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand[]";
const char *const DoomDemoPersistence::COMMAND_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand";

DoomDemo *DoomDemoPersistence::importDemo(PersistenceElement &in, long length, String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    /// OWN: returned to the caller.
    DoomDemo *demo;

    *outProblemRef = "";
    if (length < 1)
    {
        *outProblemRef = "DoomDemoPersistence: the lump is empty";
        return NULL;
    }
    labelRef = in.startLabel(DEMO_TYPE, "demo");
    demo = importFields(in, length, outProblemRef);
    in.endLabel(labelRef);
    return demo;
}

BOOLEAN DoomDemoPersistence::read(int status, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblemRef = "DoomDemoPersistence: can not read the lump";
        return FALSE;
    }
    return TRUE;
}

DoomDemo *DoomDemoPersistence::importFields(PersistenceElement &in, long length, String *outProblemRef)
{
    BOOLEAN playing[DoomDemo::MAXIMUM_PLAYERS];
    ArrayList<DoomTicCommand> commands;
    BOOLEAN ended;
    int version = 0;

    // Before Doom 1.4 the first byte is the skill, and the demo keeps neither its version nor the options
    if (!read(in.readUInt8(&version), outProblemRef))
    {
        return NULL;
    }
    if (version <= LAST_OLD_SKILL)
    {
        int episode = 0;
        int map = 0;
        if (!read(in.readUInt8(&episode), outProblemRef) || !read(in.readUInt8(&map), outProblemRef) ||
            !importPlayers(in, playing, outProblemRef))
        {
            return NULL;
        }
        const long remaining = length - OLD_HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
        if (!importCommands(in, remaining, countOf(playing), FALSE, &commands, outProblemRef) ||
            !endedAtTheMarker(remaining, commands.size(), countOf(playing), FALSE, &ended, outProblemRef))
        {
            return NULL;
        }
        if (!ended)
        {
            int endMarker = 0;
            if (!read(in.readUInt8(&endMarker), outProblemRef) || !checkEndMarker(endMarker, outProblemRef))
            {
                return NULL;
            }
        }
        if (!skipTheRest(in, restAfterTheEnd(remaining, commands.size(), FALSE), outProblemRef))
        {
            return NULL;
        }
        return new DoomDemo(DoomDemo::NO_VERSION, version, episode, map, 0, FALSE, FALSE, FALSE, 0, playing,
                            commands);
    }
    if (version < FIRST_VERSION || version > DoomDemo::LONG_TICS_VERSION)
    {
        // A demo of another engine (Heretic, Hexen, Boom, ...)
        if (in.skip(length - 1) != PERSISTENCE_OK)
        {
            *outProblemRef = "DoomDemoPersistence: can not skip the lump";
        }
        return NULL;
    }
    int skill = 0;
    int episode = 0;
    int map = 0;
    int deathmatch = 0;
    int respawn = 0;
    int fast = 0;
    int noMonsters = 0;
    int consolePlayer = 0;
    if (!read(in.readUInt8(&skill), outProblemRef) || !read(in.readUInt8(&episode), outProblemRef) ||
        !read(in.readUInt8(&map), outProblemRef) || !read(in.readUInt8(&deathmatch), outProblemRef) ||
        !read(in.readUInt8(&respawn), outProblemRef) || !read(in.readUInt8(&fast), outProblemRef) ||
        !read(in.readUInt8(&noMonsters), outProblemRef) || !read(in.readUInt8(&consolePlayer), outProblemRef) ||
        !importPlayers(in, playing, outProblemRef))
    {
        return NULL;
    }
    const BOOLEAN longTics = version == DoomDemo::LONG_TICS_VERSION;
    const long remaining = length - HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
    if (!importCommands(in, remaining, countOf(playing), longTics, &commands, outProblemRef) ||
        !endedAtTheMarker(remaining, commands.size(), countOf(playing), longTics, &ended, outProblemRef))
    {
        return NULL;
    }
    if (!ended)
    {
        int endMarker = 0;
        if (!read(in.readUInt8(&endMarker), outProblemRef) || !checkEndMarker(endMarker, outProblemRef))
        {
            return NULL;
        }
    }
    if (!skipTheRest(in, restAfterTheEnd(remaining, commands.size(), longTics), outProblemRef))
    {
        return NULL;
    }
    return new DoomDemo(version, skill, episode, map, deathmatch, respawn != 0, fast != 0, noMonsters != 0,
                        consolePlayer, playing, commands);
}

BOOLEAN DoomDemoPersistence::importPlayers(PersistenceElement &in, BOOLEAN *outPlayingRef, String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = in.startLabel(PLAYERS_TYPE, "playersInGame");
    BOOLEAN imported = TRUE;
    long i;

    for (i = 0; i < DoomDemo::MAXIMUM_PLAYERS && imported; i++)
    {
        int inGame = 0;
        imported = read(in.readUInt8(&inGame), outProblemRef);
        outPlayingRef[i] = inGame != 0;
    }
    in.endLabel(labelRef);
    if (!imported)
    {
        return FALSE;
    }
    if (countOf(outPlayingRef) == 0)
    {
        *outProblemRef = "DoomDemoPersistence: nobody plays";
        return FALSE;
    }
    return TRUE;
}

long DoomDemoPersistence::countOf(const BOOLEAN *playingRef)
{
    long count = 0;
    long i;

    for (i = 0; i < DoomDemo::MAXIMUM_PLAYERS; i++)
    {
        count += playingRef[i] ? 1 : 0;
    }
    return count;
}

long DoomDemoPersistence::commandSize(BOOLEAN longTics)
{
    return longTics ? 5 : 4;
}

/**
The tics that fit in the remaining bytes before the END_MARKER
*/
long DoomDemoPersistence::ticsOf(long remaining, long players, BOOLEAN longTics)
{
    const long tics = (remaining - 1) / (commandSize(longTics) * players);

    return tics > 0 ? tics : 0;
}

/**
Whether the commands read ended at a command that starts with the
END_MARKER; else the END_MARKER follows them. Throws IOException when
there is no room for it
*/
BOOLEAN DoomDemoPersistence::endedAtTheMarker(long remaining, long commandCount, long players, BOOLEAN longTics,
                                              BOOLEAN *outEndedRef, String *outProblemRef)
{
    if (commandCount < ticsOf(remaining, players, longTics) * players)
    {
        *outEndedRef = TRUE;
        return TRUE;
    }
    if (commandCount * commandSize(longTics) >= remaining)
    {
        *outProblemRef = "DoomDemoPersistence: the lump ends before the end marker";
        return FALSE;
    }
    *outEndedRef = FALSE;
    return TRUE;
}

BOOLEAN DoomDemoPersistence::skipTheRest(PersistenceElement &in, long count, String *outProblemRef)
{
    if (count > 0 && in.skip(count) != PERSISTENCE_OK)
    {
        *outProblemRef = "DoomDemoPersistence: can not skip the lump";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomDemoPersistence::checkEndMarker(int endMarker, String *outProblemRef)
{
    if (endMarker != END_MARKER)
    {
        *outProblemRef = "DoomDemoPersistence: no end marker after the commands";
        return FALSE;
    }
    return TRUE;
}

/**
The bytes after the END_MARKER
*/
long DoomDemoPersistence::restAfterTheEnd(long remaining, long commandCount, BOOLEAN longTics)
{
    const long rest = remaining - commandCount * commandSize(longTics) - 1;

    return rest > 0 ? rest : 0;
}

/**
The commands of the remaining bytes, up to a command that starts with the
END_MARKER
*/
BOOLEAN DoomDemoPersistence::importCommands(PersistenceElement &in, long remaining, long players, BOOLEAN longTics,
                                            ArrayList<DoomTicCommand> *outCommandsRef, String *outProblemRef)
{
    const long tics = ticsOf(remaining, players, longTics);
    BOOLEAN ended = FALSE;
    BOOLEAN imported = TRUE;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = in.startLabel(COMMANDS_TYPE, "commands");
    long i;

    outCommandsRef->ensureCapacity(tics * players);
    for (i = 0; i < tics * players && !ended && imported; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *commandLabelRef = in.startLabel(COMMAND_TYPE, "command");
        int forwardMove = 0;
        imported = read(in.readInt8(&forwardMove), outProblemRef);
        ended = imported && (forwardMove & 0xFF) == END_MARKER;
        if (imported && !ended)
        {
            int sideMove = 0;
            int turn = 0;
            int buttons = 0;
            long angleTurn = 0;
            imported = read(in.readInt8(&sideMove), outProblemRef);
            if (imported && longTics)
            {
                imported = read(in.readInt16LE(&turn), outProblemRef);
                angleTurn = turn;
            }
            else if (imported)
            {
                imported = read(in.readUInt8(&turn), outProblemRef);
                angleTurn = (long)(short)(((long)turn) << 8);
            }
            imported = imported && read(in.readUInt8(&buttons), outProblemRef);
            if (imported)
            {
                outCommandsRef->add(DoomTicCommand(forwardMove, sideMove, angleTurn, buttons));
            }
        }
        in.endLabel(commandLabelRef);
    }
    in.endLabel(labelRef);
    if (!imported)
    {
        return FALSE;
    }
    if (outCommandsRef->size() % players != 0)
    {
        *outProblemRef = "DoomDemoPersistence: the last tic has not the commands of every player";
        return FALSE;
    }
    return TRUE;
}
