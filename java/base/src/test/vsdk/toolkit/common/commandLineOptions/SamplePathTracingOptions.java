package vsdk.toolkit.common.commandLineOptions;

/**
Options that apply only with `--method path-tracing`
*/
class SamplePathTracingOptions extends CommandLineOptionGroup
{
    final IntegerOption samplesPerPixel;
    final FlagOption russianRoulette;

    SamplePathTracingOptions(ChoiceOption method)
    {
        super("path-tracing", "Path tracing options");
        samplesPerPixel = new IntegerOption("path-tracing-samples-per-pixel", "N", "Paths traced through each pixel.",
            16);
        russianRoulette = new FlagOption("path-tracing-russian-roulette", "End paths at random, unbiased.", false,
            true);
        samplesPerPixel.setRange(1, 1000000);
        addOption(samplesPerPixel);
        addOption(russianRoulette);
        setRequirement(method, 1);
    }
}
