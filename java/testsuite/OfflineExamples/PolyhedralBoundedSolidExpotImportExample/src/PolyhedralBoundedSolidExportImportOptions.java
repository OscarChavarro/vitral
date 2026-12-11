import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;

/**
The options of the program: the model whose solids are exported and read
back (formerly the system property `-Dmodel`)
*/
final class PolyhedralBoundedSolidExportImportOptions extends CommandLineOptionGroup
{
    enum Model {
        MOON_MOTIF,
        BOWL
    }

    private static final CommandLineChoice[] MODELS = {
        new CommandLineChoice("moon-motif", Model.MOON_MOTIF.ordinal(),
            "Two cylinders forming a crescent moon motif; writes output/solidA.step and output/solidB.step"),
        new CommandLineChoice("bowl", Model.BOWL.ordinal(),
            "The CsgKurlanderBowl family: the bowl base (a sphere shell clipped by a cylinder) and the union of "
            + "its 40 motifs (20 moons and 20 stars); writes output/bowlBase.step and output/bowlMotifs.step")
    };

    private final ChoiceOption model;

    PolyhedralBoundedSolidExportImportOptions()
    {
        super("exportImport", "Model options");
        model = new ChoiceOption("model", "MODEL", "Model to build, export and read back.", MODELS,
            Model.MOON_MOTIF.ordinal());
        model.setRequired();
        addOption(model);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Builds the two solids of the selected model, exports each one to an AP242 STEP "
            + "file in millimetres under output/ (relative to the working directory), and reads them back to "
            + "verify the round trip.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    Model getModel()
    {
        return Model.values()[model.getValue()];
    }
}
