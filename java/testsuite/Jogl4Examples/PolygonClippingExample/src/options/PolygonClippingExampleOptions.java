package options;

import model.PolygonClippingFixtures;
import model.PolygonSurfaceTessellationMode;
import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.CommandLineValueParser;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The options of the polygon clipping example. The settings that are not given
keep the values of the model (`is...Given` tells which ones were given). The
window system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
public class PolygonClippingExampleOptions extends CommandLineOptionGroup
{
    private static final CommandLineChoice[] TESSELLATION_MODES = {
        new CommandLineChoice("glu", PolygonSurfaceTessellationMode.GLU.ordinal(), "GLU tessellator"),
        new CommandLineChoice("monotone-decomposition", PolygonSurfaceTessellationMode.MONOTONE_DECOMPOSITION.ordinal(),
            "Decomposition in monotone polygons (VITRAL)")
    };
    private static final String DEFAULT_OUTPUT_FILE = "output.png";

    private final FlagOption offline;
    private final FileOption output;
    private final StringOption fixture;
    private final FlagOption wires;
    private final FlagOption surfaces;
    private final FlagOption points;
    private final ChoiceOption tessellationMode;
    // Set by resolveFixture, from the number or the name of --fixture
    private int fixtureIndex;

    public PolygonClippingExampleOptions()
    {
        super("polygon-clipping", "Polygon clipping example options");
        offline = new FlagOption("offline", "Render one image to the --output file, without a window, and exit.",
            false, false);
        output = new FileOption("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE);
        fixture = new StringOption("fixture", "FIXTURE", "Clipping case shown first: its number (1 to the number "
            + "of cases) or its name (TRIANGLE_VS_QUAD...), as listed above.", null);
        wires = new FlagOption("wires", "Draw the edges of the polygons.", true, true);
        surfaces = new FlagOption("surfaces", "Fill the polygons.", true, true);
        points = new FlagOption("points", "Draw the vertices of the polygons.", true, true);
        tessellationMode = new ChoiceOption("tessellation-mode", "MODE", "Tessellation of the filled polygons.",
            TESSELLATION_MODES, PolygonSurfaceTessellationMode.GLU.ordinal());
        fixtureIndex = 0;
        addOption(offline);
        addOption(output);
        addOption(fixture);
        addOption(wires);
        addOption(surfaces);
        addOption(points);
        addOption(tessellationMode);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        StringBuilder description = new StringBuilder("Clips pairs of polygons with the Weiler-Atherton algorithm "
            + "and shows the inner and outer results. Clipping cases:");
        final int count = PolygonClippingFixtures.CASES.length;
        for ( int i = 0; i < count; i++ ) {
            description.append(' ').append(i + 1).append('=').append(PolygonClippingFixtures.CASES[i].name())
                .append(i + 1 < count ? "," : ".");
        }
        parser.setDescription(description.toString());
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    private static boolean isNumber(String text)
    {
        if ( text.isEmpty() ) {
            return false;
        }
        for ( int i = 0; i < text.length(); i++ ) {
            if ( !Character.isDigit(text.charAt(i)) ) {
                return false;
            }
        }
        return true;
    }

    private static int findFixtureByName(String name)
    {
        for ( int i = 0; i < PolygonClippingFixtures.CASES.length; i++ ) {
            if ( name.equalsIgnoreCase(PolygonClippingFixtures.CASES[i].name()) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    Finds the case of `--fixture` after a parse that succeeded, or adds an
    error to the result when there is no such case
    */
    public void resolveFixture(CommandLineParseResult result)
    {
        if ( result.getStatus() != CommandLineParseResult.ParseStatus.OK || !fixture.isGiven() ) {
            return;
        }
        final String value = fixture.getValue();
        final int count = PolygonClippingFixtures.CASES.length;
        int index = -1;
        if ( isNumber(value) ) {
            int[] number = {0};
            if ( CommandLineValueParser.parseInteger(value, number) && number[0] >= 1 && number[0] <= count ) {
                index = number[0] - 1;
            }
        }
        else {
            index = findFixtureByName(value);
        }
        if ( index < 0 ) {
            result.getDiagnostics().addError("option '--fixture': '" + value
                + "' is neither a case number from 1 to " + count + " nor the name of a case");
            result.setStatus(CommandLineParseResult.ParseStatus.ERROR_FOUND);
            return;
        }
        fixtureIndex = index;
    }

    public boolean isOffline()
    {
        return offline.getValue();
    }

    public String getOutputFile()
    {
        return output.getValue();
    }

    public boolean isFixtureGiven()
    {
        return fixture.isGiven();
    }

    /**
    @return the index (from zero) of the case of `--fixture`
    */
    public int getFixtureIndex()
    {
        return fixtureIndex;
    }

    public boolean isWiresGiven()
    {
        return wires.isGiven();
    }

    public boolean getWires()
    {
        return wires.getValue();
    }

    public boolean isSurfacesGiven()
    {
        return surfaces.isGiven();
    }

    public boolean getSurfaces()
    {
        return surfaces.getValue();
    }

    public boolean isPointsGiven()
    {
        return points.isGiven();
    }

    public boolean getPoints()
    {
        return points.getValue();
    }

    public boolean isTessellationModeGiven()
    {
        return tessellationMode.isGiven();
    }

    public PolygonSurfaceTessellationMode getTessellationMode()
    {
        return PolygonSurfaceTessellationMode.values()[tessellationMode.getValue()];
    }
}
