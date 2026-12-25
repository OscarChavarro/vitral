package vsdk.toolkit.io.geometry.doom;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.physics.doom.DoomDemo;
import vsdk.toolkit.physics.doom.DoomTicCommand;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The demos of the Doom engine: headers of Doom 1.9 (13 bytes), of the long
tics (version 111) and of the demos before Doom 1.4 (7 bytes), each tic with
the commands of the players in the game, and the end marker.
*/
class DoomDemoPersistenceTest
{
    private static final int MARKER = DoomDemoPersistence.END_MARKER;

    private static byte[] bytesOf(int... values)
    {
        byte[] bytes = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            bytes[i] = (byte)values[i];
        }
        return bytes;
    }

    private static DoomDemo read(byte[] bytes) throws IOException
    {
        return DoomDemoPersistence.importDemo(FilePersistenceElement.ofBytes(bytes), bytes.length);
    }

    @Test
    void given_demoOfDoom19_when_read_then_itsHeaderAndCommands() throws IOException
    {
        // Arrange: E1M5 at skill 3, the player 1 alone, 2 tics: running forward turning left, and use
        byte[] bytes = bytesOf(109, 3, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0,
            0x32, 0xF8, 0x05, 0x01,
            0, 0, 0, DoomTicCommand.USE,
            MARKER);

        // Action
        DoomDemo demo = read(bytes);

        // Assert
        assertThat(demo.getVersion()).isEqualTo(109);
        assertThat(demo.getSkill()).isEqualTo(3);
        assertThat(demo.getMapName(true)).isEqualTo("E1M5");
        assertThat(demo.getMapName(false)).isEqualTo("MAP05");
        assertThat(demo.getConsolePlayer()).isEqualTo(0);
        assertThat(demo.isPlaying(0)).isTrue();
        assertThat(demo.isPlaying(1)).isFalse();
        assertThat(demo.getPlayerCount()).isEqualTo(1);
        assertThat(demo.getTicCount()).isEqualTo(2);
        DoomTicCommand first = demo.getCommand(0, 0);
        assertThat(first.getForwardMove()).isEqualTo(0x32);
        assertThat(first.getSideMove()).isEqualTo(-8);
        assertThat(first.getTurn()).isEqualTo(0x0500);
        assertThat(first.isAttacking()).isTrue();
        assertThat(demo.getCommand(1, 0).isUsing()).isTrue();
    }

    @Test
    void given_twoPlayersAndLongTics_when_read_then_commandsOfEachPlayerInEachTic() throws IOException
    {
        // Arrange: the players 1 and 3, the view of the player 3, turns of 16 bits
        byte[] bytes = bytesOf(DoomDemo.LONG_TICS_VERSION, 2, 1, 1, 1, 0, 0, 0, 2, 1, 0, 1, 0,
            0x19, 0, 0x34, 0x12, 0,
            0xE7, 0, 0xCC, 0xFF, 0,
            MARKER);

        // Action
        DoomDemo demo = read(bytes);

        // Assert
        assertThat(demo.getPlayerCount()).isEqualTo(2);
        assertThat(demo.getTicCount()).isEqualTo(1);
        assertThat(demo.getDeathmatch()).isEqualTo(1);
        assertThat(demo.getPlayerIndex(2)).isEqualTo(1);
        assertThat(demo.getCommand(0, 0).getTurn()).isEqualTo(0x1234);
        assertThat(demo.getCommand(0, 1).getForwardMove()).isEqualTo(-0x19);
        assertThat(demo.getCommand(0, 1).getTurn()).isEqualTo(-0x34);
    }

    @Test
    void given_demoBeforeDoom14_when_read_then_noVersionNorOptions() throws IOException
    {
        // Arrange
        byte[] bytes = bytesOf(2, 1, 3, 1, 0, 0, 0, 0x19, 0, 0, 0, MARKER);

        // Action
        DoomDemo demo = read(bytes);

        // Assert
        assertThat(demo.getVersion()).isEqualTo(DoomDemo.NO_VERSION);
        assertThat(demo.getSkill()).isEqualTo(2);
        assertThat(demo.getMapName(true)).isEqualTo("E1M3");
        assertThat(demo.getTicCount()).isEqualTo(1);
    }

    @Test
    void given_bytesAfterTheEndMarker_when_read_then_theDemoEndsAtTheMarker() throws IOException
    {
        // Arrange: 1 tic, the marker and 4 more bytes
        byte[] bytes = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0,
            0x19, 0, 0, 0, MARKER, 1, 2, 3, 4);

        // Action
        DoomDemo demo = read(bytes);

        // Assert
        assertThat(demo.getTicCount()).isEqualTo(1);
    }

    @Test
    void given_otherEngineOrNoMarkerOrNobody_when_read_then_nullOrFails() throws IOException
    {
        // Arrange
        byte[] otherEngine = bytesOf(202, 3, 1, 1, MARKER);
        byte[] noMarker = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0, 0, 0, 0x19);
        byte[] nobody = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, MARKER);

        // Action and assert
        assertThat(read(otherEngine)).isNull();
        assertThatThrownBy(() -> read(noMarker)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> read(nobody)).isInstanceOf(IOException.class);
    }

    @Test
    void given_lumpsThatEndTooSoon_when_read_then_fail()
    {
        // Arrange
        byte[] justTheVersion = bytesOf(109);
        byte[] withoutPlayers = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1);
        byte[] withoutCommands = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0);
        byte[] onePlayerOfTwo = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0,
            0x19, 0, 0, 0, MARKER, 0, 0, 0, 0);

        // Action and assert
        assertThatThrownBy(() -> read(justTheVersion)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> read(withoutPlayers)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> read(withoutCommands)).isInstanceOf(IOException.class);
        assertThatThrownBy(() -> read(onePlayerOfTwo)).isInstanceOf(IOException.class);
    }

    @Test
    void given_aLengthThatTheDataDoNotHave_when_read_then_fails()
    {
        // Arrange: 2 of the 4 bytes of the first command, with short and long tics, and a demo of another engine
        byte[] shortTics = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0);
        byte[] longTics = bytesOf(DoomDemo.LONG_TICS_VERSION, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0x19, 0);
        byte[] noCommand = bytesOf(109, 3, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0);
        byte[] otherEngine = bytesOf(202, 3);

        // Action and assert
        for ( byte[] lump : new byte[][] {shortTics, longTics, noCommand, otherEngine} ) {
            assertThatThrownBy(() -> DoomDemoPersistence.importDemo(FilePersistenceElement.ofBytes(lump), 100))
                .isInstanceOf(IOException.class);
        }
        assertThatThrownBy(() -> DoomDemoPersistence.importDemo(FilePersistenceElement.ofBytes(shortTics), 0))
            .isInstanceOf(IOException.class);
    }
}
