import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;

/**
The options of the program: the wave file it writes, if any
*/
final class SoundPlayerOptions extends CommandLineOptionGroup
{
    private final FileOption output;

    SoundPlayerOptions()
    {
        super("soundPlayer", "Output options");
        output = new FileOption("output", "Wave file to write with the sound, instead of playing it.", "");
        output.setShortName('o');
        addOption(output);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Plays a wave file (WAV) of PCM samples, or a sound lump (DS* or DP*) of a WAD file "
            + "of Doom, on the sound card of the platform.");
        parser.setOperandCount(1, 2);
        parser.addGroup(this);
    }

    /**
    The wave file to write, or an empty name to play the sound
    */
    String getOutputFile()
    {
        return output.getValue();
    }
}
