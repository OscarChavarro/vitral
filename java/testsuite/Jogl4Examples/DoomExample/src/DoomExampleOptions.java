import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The options of the Doom map viewer, and its operand, the WAD file. The window
system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
final class DoomExampleOptions extends CommandLineOptionGroup
{
    // Relative to the directory of this program, where it is meant to be run
    private static final String DEFAULT_WAD_FILE = "../../../../etc/wad/doom.wad";
    private static final String DEFAULT_SKY_FLAT = "F_SKY1";

    private final StringOption map;
    private final StringOption sky;
    private final StringOption skyTexture;
    private String wadFile;

    DoomExampleOptions()
    {
        super("doom", "Doom map viewer options");
        map = new StringOption("map", "NAME", "First map to show (E1M1, MAP01); by default the first map of the "
            + "file.", null);
        sky = new StringOption("sky", "FLAT", "Flat of the ceilings of the sky, which are not drawn (Hexen: F_SKY, "
            + "Strife: F_SKY001).", DEFAULT_SKY_FLAT);
        skyTexture = new StringOption("sky-texture", "NAME", "Sky texture of every map; by default the one of the "
            + "Doom engine for each map (Strife: SKYMNT02).", null);
        wadFile = DEFAULT_WAD_FILE;
        addOption(map);
        addOption(sky);
        addOption(skyTexture);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Shows the maps of the WAD file FILE.wad (by default etc/wad/doom.wad), where the "
            + "player walks without a game. VITRAL has no WAD files: copy yours to etc/wad (doom.wad, or "
            + "freedoom1.wad of Freedoom, https://freedoom.github.io/).");
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Takes the WAD file from the operand of a parse that succeeded, if any
    */
    void takeOperands(CommandLineParseResult result)
    {
        if ( result.getOperandCount() > 0 ) {
            wadFile = result.getOperand(0);
        }
    }

    String getWadFile()
    {
        return wadFile;
    }

    /**
    @return the first map to show, empty for the first one of the file
    */
    String getMapName()
    {
        return map.hasValue() ? map.getValue() : "";
    }

    String getSkyFlat()
    {
        return sky.getValue();
    }

    /**
    @return the sky texture of every map, empty for the one of each map
    */
    String getSkyTexture()
    {
        return skyTexture.hasValue() ? skyTexture.getValue() : "";
    }
}
