package options;

import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;

/**
The options of the MD2 viewer, and its operand, the model file. The window
system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
public class Md2ExampleOptions extends CommandLineOptionGroup
{
    // Relative to the directory of this program, where it is meant to be run
    private static final String DEFAULT_MODEL_FILE = "../../../../etc/md2/samourai.md2";

    private final FileOption events;
    private final FileOption commands;
    private final HostPortOption connect;
    private final TextPairOption select;
    private String modelFile;

    public Md2ExampleOptions()
    {
        super("md2", "MD2 viewer options");
        events = new FileOption("events", "Read the model through a MonitoredPersistenceElement and write its "
            + "events as NDJSON to FILE (doc/persistenceEventFormat.md).", null);
        commands = new FileOption("commands", "Poll FILE for GuiViewerCommand lines.", null);
        connect = new HostPortOption("connect", "Connect to an external tool: the events go out and the commands "
            + "come in on the same socket.");
        select = new TextPairOption("select", "NAME TYPE", "Apply one selectElement command at start (element "
            + "name and type, as md2.triangles.triangle[66] int[][]).");
        modelFile = DEFAULT_MODEL_FILE;
        addOption(events);
        addOption(commands);
        addOption(connect);
        addOption(select);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Shows the Quake II MD2 model MODEL.md2 (by default etc/md2/samourai.md2) and "
            + "connects it to external tools. Escape ends it.");
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Takes the model file from the operand of a parse that succeeded, if any
    */
    public void takeOperands(CommandLineParseResult result)
    {
        if ( result.getOperandCount() > 0 ) {
            modelFile = result.getOperand(0);
        }
    }

    public String getModelFile()
    {
        return modelFile;
    }

    public boolean isEventsFileGiven()
    {
        return events.isGiven();
    }

    public String getEventsFile()
    {
        return events.getValue();
    }

    public boolean isCommandsFileGiven()
    {
        return commands.isGiven();
    }

    public String getCommandsFile()
    {
        return commands.getValue();
    }

    public boolean shouldConnect()
    {
        return connect.isGiven();
    }

    public String getConnectHost()
    {
        return connect.getHost();
    }

    public int getConnectPort()
    {
        return connect.getPort();
    }

    public boolean shouldSelect()
    {
        return select.isGiven();
    }

    public String getSelectElementName()
    {
        return select.getFirst();
    }

    public String getSelectType()
    {
        return select.getSecond();
    }
}
