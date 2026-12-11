package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
The sample program: its parser and its groups
*/
class SampleProgram
{
    final SampleGeneralOptions general;
    final SamplePathTracingOptions pathTracing;
    final SampleWindowOptions window;
    final CommandLineParser parser;

    SampleProgram(boolean passWindowOptionsToToolkit)
    {
        general = new SampleGeneralOptions();
        pathTracing = new SamplePathTracingOptions(general.method);
        window = new SampleWindowOptions(passWindowOptionsToToolkit);
        parser = new CommandLineParser("sample", "[options] SCENE");
        parser.setDescription("Renders SCENE with the selected method. A sample of every kind of option, "
            + "for the tests of the command line framework.");
        parser.setOperandCount(1, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(general);
        parser.addGroup(pathTracing);
        parser.addGroup(window);
    }

    /**
    Parses the arguments (without the program name)
    */
    CommandLineParseResult parse(String... arguments)
    {
        ArrayList<String> list = new ArrayList<String>();
        for ( String argument : arguments ) {
            list.add(argument);
        }
        return parser.parse(list);
    }
}
