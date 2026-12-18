import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.Locale;

import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.io.sound.WavPersistence;
import vsdk.toolkit.io.sound.doom.DoomSoundLumpPersistence;
import vsdk.toolkit.media.doom.DoomSoundLump;
import vsdk.toolkit.media.sound.Audio;
import vsdk.toolkit.media.sound.JavaSoundDevice;
import vsdk.toolkit.media.sound.PcmSound;
import vsdk.toolkit.media.sound.PcmSoundPlayer;
import vsdk.toolkit.media.sound.SoundDevice;
import vsdk.toolkit.media.sound.StreamedPcmSoundOutput;

public final class SoundPlayerExample
{
    /// The milliseconds between two lines of the position
    private static final int REPORT_PERIOD = 100;

    private SoundPlayerExample()
    {
    }

    private static PcmSound readLump(PersistenceElement in, String name) throws IOException
    {
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final int index = directory.findLump(name);
        if ( index < 0 ) {
            throw new IOException("there is no lump " + name);
        }
        final WadLump entry = directory.getLump(index);
        in.seek(entry.getPosition());
        final DoomSoundLump lump = DoomSoundLumpPersistence.importSoundLump(in, entry.getSize(), name);
        return lump == null ? null : lump.getSound();
    }

    /**
    The sound of a wave file, or of a lump of a WAD file when it has a name;
    null when it is not a sound that can be played
    */
    private static PcmSound readSound(String fileName, String lumpName) throws IOException
    {
        try ( FileInputStream stream = new FileInputStream(fileName) ) {
            final FilePersistenceElement in = new FilePersistenceElement(stream);
            if ( !lumpName.isEmpty() ) {
                return readLump(in, lumpName);
            }
            return WavPersistence.importWav(in, (int)new File(fileName).length());
        }
    }

    private static void writeSound(String fileName, PcmSound sound) throws IOException
    {
        try ( FileOutputStream stream = new FileOutputStream(fileName) ) {
            WavPersistence.exportWav(new FilePersistenceElement(stream), sound);
        }
    }

    private static boolean playSound(PcmSound sound) throws InterruptedException
    {
        final SoundDevice device = new JavaSoundDevice();
        final PcmSoundPlayer player = new PcmSoundPlayer(sound, new StreamedPcmSoundOutput(sound, device));
        if ( !player.play() ) {
            return false;
        }
        System.out.println("Device: " + device.getSampleRate() + " Hz, " + Audio.nameOfChannels(device.getChannels())
            + ", periods of " + device.getFramesPerPeriod() + " frames");
        while ( player.getState() == PcmSoundPlayer.PLAYING ) {
            reportPosition(player.getPosition(), sound);
            Thread.sleep(REPORT_PERIOD);
        }
        player.dispose();
        reportPosition(sound.getDuration(), sound);
        System.out.println();
        return true;
    }

    private static void reportPosition(double position, PcmSound sound)
    {
        System.out.print(String.format(Locale.ROOT, "\r%.2f / %.2f s", position, sound.getDuration()));
        System.out.flush();
    }

    public static void main(String[] args) throws InterruptedException
    {
        final SoundPlayerOptions options = new SoundPlayerOptions();
        final CommandLineParser parser = new CommandLineParser("SoundPlayerExample", "[options] FILE [LUMP]");
        options.configure(parser);
        final CommandLineParseResult result = parser.parse(args);
        final int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        final String lumpName = result.getOperandCount() > 1 ? result.getOperand(1) : "";

        try {
            final PcmSound sound = readSound(result.getOperand(0), lumpName);
            if ( sound == null ) {
                System.err.println("Error: it is not a sound that can be played");
                System.exit(1);
            }
            System.out.println("Sound: " + sound.describeFormat()
                + String.format(Locale.ROOT, ", %.2f s", sound.getDuration()));
            if ( !options.getOutputFile().isEmpty() ) {
                writeSound(options.getOutputFile(), sound);
            }
            else if ( !playSound(sound) ) {
                System.err.println("Error: there is no sound device, or another program uses it");
                System.exit(1);
            }
        }
        catch ( IOException e ) {
            System.err.println("Error: " + e.getMessage());
            System.exit(1);
        }
    }
}
