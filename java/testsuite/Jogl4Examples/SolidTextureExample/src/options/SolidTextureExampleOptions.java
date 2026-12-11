package options;

import model.SolidTextureModel;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The options of the program, and its operand, the scene file. The window
system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
public class SolidTextureExampleOptions extends CommandLineOptionGroup
{
    private final StringOption tangibleServer;
    private String sceneFile;

    public SolidTextureExampleOptions()
    {
        super("solidTexture", "Solid texture viewer options");
        tangibleServer = new StringOption("tangible-server", "URL", "Websocket URL of the tangible interface "
            + "server (see cpp/testsuite/Tools/TangibleInterfaceMarkersDetectorServer); by default "
            + "ws://localhost:8090/v1/values.", null);
        sceneFile = null;
        addOption(tangibleServer);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Shows the solid textures of the mesh or scene FILE (any format of "
            + "EnvironmentPersistence: obj, 3ds, ply...) in a window, and moves it with the "
            + "poses of a tangible interface server; without FILE, a file dialog asks for it.");
        parser.setOperandCount(0, 1);
        parser.addGroup(this);
    }

    /**
    Takes the scene file from the operand of a parse that succeeded, if any
    */
    public void takeOperands(CommandLineParseResult result)
    {
        if ( result.getOperandCount() > 0 ) {
            sceneFile = result.getOperand(0);
        }
    }

    /**
    @return the scene file, or null when the user must choose it
    */
    public String getSceneFile()
    {
        return sceneFile;
    }

    /**
    Gives to the model the settings of the options that were given
    */
    public void applyTo(SolidTextureModel model)
    {
        if ( tangibleServer.isGiven() ) {
            model.setTangibleServiceUrl(tangibleServer.getValue());
        }
    }
}
