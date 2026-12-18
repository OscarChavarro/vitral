package vsdk.toolkit.io.sound.doom;

import java.io.IOException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.doom.DoomSoundLump;

import static org.assertj.core.api.Assertions.assertThat;

/**
The sound lumps of Doom of both kinds, as samples with the words of a player.
*/
class DoomSoundLumpPersistenceTest
{
    private static DoomSoundLump read(byte[] bytes, String name) throws IOException
    {
        return DoomSoundLumpPersistence.importSoundLump(FilePersistenceElement.ofBytes(bytes), bytes.length, name);
    }

    @Test
    void readsADigitizedSoundWithItsOwnSamples() throws IOException
    {
        final byte[] bytes = new byte[8 + 100];
        bytes[0] = 3;
        bytes[2] = 0x11;
        bytes[3] = 0x2B;
        bytes[4] = 100;

        DoomSoundLump lump = read(bytes, "DSPISTOL");

        assertThat(lump.getName()).isEqualTo("DSPISTOL");
        assertThat(lump.getDescription()).isEqualTo("11025 Hz, 8 bits, mono");
        assertThat(lump.describe()).isEqualTo("DSPISTOL  11025 Hz, 8 bits, mono");
        assertThat(lump.getSound().getFrameCount()).isEqualTo(68);
    }

    @Test
    void readsASoundOfThePcSpeakerAsSquareWaves() throws IOException
    {
        DoomSoundLump lump = read(new byte[] {0, 0, 2, 0, 1, 1}, "DPPISTOL");

        assertThat(lump.getDescription()).isEqualTo("PC speaker, 2 tones");
        assertThat(lump.getSound().getSampleRate()).isEqualTo(DoomSoundLumpPersistence.PC_SPEAKER_SAMPLE_RATE);
        assertThat(lump.getSound().getFrameCount()).isEqualTo(2 * 308);
    }

    @Test
    void givesNothingForALumpThatDmxDoesNotPlay() throws IOException
    {
        assertThat(read(new byte[] {0, 0, 2, 0, 1, 1}, "DSPISTOL")).isNull();
        assertThat(read(new byte[] {3, 0, 2, 0, 1, 1}, "DPPISTOL")).isNull();
    }
}
