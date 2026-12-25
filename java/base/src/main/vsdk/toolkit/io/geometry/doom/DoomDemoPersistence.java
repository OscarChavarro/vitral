package vsdk.toolkit.io.geometry.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.physics.doom.DoomDemo;
import vsdk.toolkit.physics.doom.DoomTicCommand;

/**
Reads the demos of the Doom engine (the DEMO* lumps, the .lmp files), as
G_DoPlayDemo and G_ReadDemoTiccmd read them. From Doom 1.4 the header has the
version, the skill, the episode, the map, deathmatch, respawn, fast, no
monsters, the player of the view and whether each of the 4 players plays;
before it, only the skill, the episode, the map and the players. Then each
tic has a command for each player that plays: the move forward and sideways
(signed bytes), the turn (the high byte of 16 bits, or the 16 bits with
DoomDemo.LONG_TICS_VERSION) and the buttons, until the byte END_MARKER.

As the reader reads each byte once, the number of commands follows from the
length of the lump, which in a demo of the engine ends with the END_MARKER: a
command that starts with the END_MARKER ends the demo there. What is out of
the reach of this reader is skipped: the bytes after the END_MARKER, and
every byte after the version of a demo of another engine.
*/
public final class DoomDemoPersistence
{
    public static final int END_MARKER = 0x80;
    /// The first byte of the demos before Doom 1.4 is the skill, from 0 to this one
    public static final int LAST_OLD_SKILL = 4;
    /// The version of Doom 1.4, the first one that the demos keep
    public static final int FIRST_VERSION = 104;
    /// The bytes of the header before the players, from Doom 1.4 and before it
    public static final int HEADER_SIZE = 9;
    public static final int OLD_HEADER_SIZE = 3;

    private static final String DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static final String PLAYERS_TYPE = "boolean[]";
    private static final String COMMANDS_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand[]";
    private static final String COMMAND_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand";

    private DoomDemoPersistence()
    {
    }

    /**
    The demo of the next length bytes, or null when its version is not one of
    the Doom engine (from FIRST_VERSION to DoomDemo.LONG_TICS_VERSION, or a
    demo before Doom 1.4). Throws IOException when the lump can not be read,
    nobody plays or it does not end with the END_MARKER.
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomDemo importDemo(PersistenceElement in, int length) throws IOException
    {
        if ( length < 1 ) {
            throw new IOException("DoomDemoPersistence: the lump is empty");
        }
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(DEMO_TYPE, "demo");
        try {
            return importFields(in, length);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private static DoomDemo importFields(PersistenceElement in, int length) throws IOException
    {
        // Before Doom 1.4 the first byte is the skill, and the demo keeps neither its version nor the options
        final int version = in.readUInt8();
        if ( version <= LAST_OLD_SKILL ) {
            final int episode = in.readUInt8();
            final int map = in.readUInt8();
            final boolean[] playing = importPlayers(in);
            final int remaining = length - OLD_HEADER_SIZE - DoomDemo.MAXIMUM_PLAYERS;
            ArrayList<DoomTicCommand> commands = importCommands(in, remaining, countOf(playing), false);
            if ( !endedAtTheMarker(remaining, commands.size(), countOf(playing), false) ) {
                final int endMarker = in.readUInt8();
                checkEndMarker(endMarker);
            }
            skipTheRest(in, restAfterTheEnd(remaining, commands.size(), false));
            return new DoomDemo(DoomDemo.NO_VERSION, version, episode, map, 0, false, false, false, 0, playing,
                commands);
        }
        if ( version < FIRST_VERSION || version > DoomDemo.LONG_TICS_VERSION ) {
            // A demo of another engine (Heretic, Hexen, Boom, ...)
            in.skip(length - 1);
            return null;
        }
        final int skill = in.readUInt8();
        final int episode = in.readUInt8();
        final int map = in.readUInt8();
        final int deathmatch = in.readUInt8();
        final int respawn = in.readUInt8();
        final int fast = in.readUInt8();
        final int noMonsters = in.readUInt8();
        final int consolePlayer = in.readUInt8();
        final boolean[] playing = importPlayers(in);
        final boolean longTics = version == DoomDemo.LONG_TICS_VERSION;
        final int remaining = length - HEADER_SIZE - DoomDemo.MAXIMUM_PLAYERS;
        ArrayList<DoomTicCommand> commands = importCommands(in, remaining, countOf(playing), longTics);
        if ( !endedAtTheMarker(remaining, commands.size(), countOf(playing), longTics) ) {
            final int endMarker = in.readUInt8();
            checkEndMarker(endMarker);
        }
        skipTheRest(in, restAfterTheEnd(remaining, commands.size(), longTics));
        return new DoomDemo(version, skill, episode, map, deathmatch, respawn != 0, fast != 0, noMonsters != 0,
            consolePlayer, playing, commands);
    }

    private static boolean[] importPlayers(PersistenceElement in) throws IOException
    {
        boolean[] playing = new boolean[DoomDemo.MAXIMUM_PLAYERS];
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(PLAYERS_TYPE, "playersInGame");
        try {
            for ( int i = 0; i < DoomDemo.MAXIMUM_PLAYERS; i++ ) {
                final int inGame = in.readUInt8();
                playing[i] = inGame != 0;
            }
        }
        finally {
            in.endLabel(labelRef);
        }
        if ( countOf(playing) == 0 ) {
            throw new IOException("DoomDemoPersistence: nobody plays");
        }
        return playing;
    }

    /// BORROW: `playingRef`: valid during the call.
    private static int countOf(boolean[] playingRef)
    {
        int count = 0;
        for ( int i = 0; i < playingRef.length; i++ ) {
            count += playingRef[i] ? 1 : 0;
        }
        return count;
    }

    private static int commandSize(boolean longTics)
    {
        return longTics ? 5 : 4;
    }

    /**
    The tics that fit in the remaining bytes before the END_MARKER
    */
    private static int ticsOf(int remaining, int players, boolean longTics)
    {
        return Math.max(0, (remaining - 1) / (commandSize(longTics) * players));
    }

    /**
    Whether the commands read ended at a command that starts with the
    END_MARKER; else the END_MARKER follows them. Throws IOException when
    there is no room for it
    */
    private static boolean endedAtTheMarker(int remaining, int commandCount, int players, boolean longTics)
        throws IOException
    {
        if ( commandCount < ticsOf(remaining, players, longTics) * players ) {
            return true;
        }
        if ( commandCount * commandSize(longTics) >= remaining ) {
            throw new IOException("DoomDemoPersistence: the lump ends before the end marker");
        }
        return false;
    }

    private static void skipTheRest(PersistenceElement in, int count) throws IOException
    {
        if ( count > 0 ) {
            in.skip(count);
        }
    }

    private static void checkEndMarker(int endMarker) throws IOException
    {
        if ( endMarker != END_MARKER ) {
            throw new IOException("DoomDemoPersistence: no end marker after the commands");
        }
    }

    /**
    The bytes after the END_MARKER
    */
    private static int restAfterTheEnd(int remaining, int commandCount, boolean longTics)
    {
        return Math.max(0, remaining - commandCount * commandSize(longTics) - 1);
    }

    /**
    The commands of the remaining bytes, up to a command that starts with the
    END_MARKER
    */
    private static ArrayList<DoomTicCommand> importCommands(PersistenceElement in, int remaining, int players,
                                                            boolean longTics) throws IOException
    {
        final int tics = ticsOf(remaining, players, longTics);
        ArrayList<DoomTicCommand> commands = new ArrayList<DoomTicCommand>();
        boolean ended = false;
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel labelRef = in.startLabel(COMMANDS_TYPE, "commands");
        try {
            for ( int i = 0; i < tics * players && !ended; i++ ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases
                /// it.
                PersistenceLabel commandLabelRef = in.startLabel(COMMAND_TYPE, "command");
                try {
                    final int forwardMove = in.readInt8();
                    ended = (forwardMove & 0xFF) == END_MARKER;
                    if ( !ended ) {
                        final int sideMove = in.readInt8();
                        final int angleTurn = longTics ? in.readInt16LE() : (short)(in.readUInt8() << 8);
                        final int buttons = in.readUInt8();
                        commands.add(new DoomTicCommand(forwardMove, sideMove, angleTurn, buttons));
                    }
                }
                finally {
                    in.endLabel(commandLabelRef);
                }
            }
        }
        finally {
            in.endLabel(labelRef);
        }
        if ( commands.size() % players != 0 ) {
            throw new IOException("DoomDemoPersistence: the last tic has not the commands of every player");
        }
        return commands;
    }
}
