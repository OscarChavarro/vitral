package options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;

/**
The command line of the program, `[options] [INPUT.polygon]`: after the
parse, `toCommandLineOptions` gives the settings it means.
*/
public class PolygonTriangulationOptions extends CommandLineOptionGroup
{
    // Relative to the directory of this program, where it is meant to be run.
    private static final String DEFAULT_INPUT_FILE = "../../../../etc/polygons/example01.polygon";
    private static final String DEFAULT_OUTPUT_DIRECTORY = "output";
    private static final int DEFAULT_ZONE_WIDTH = 512;
    private static final int DEFAULT_ZONE_HEIGHT = 512;

    private final FileOption output;
    private final StringOption outputDirectory;
    private final IntegerOption zoneWidth;
    private final IntegerOption zoneHeight;
    private final ChoiceOption algorithm;
    private final IntegerOption triangles;
    private final DoubleOption edgeLength;

    public PolygonTriangulationOptions()
    {
        super("triangulation", "Triangulation options");
        output = new FileOption("output",
            "PNG output file; without it, output<N>.png for an input example<N>.polygon.", null);
        outputDirectory = new StringOption("output-dir", "DIR", "Directory of the output file, created if needed "
            + "(output, unless an output file is given).", null);
        zoneWidth = new IntegerOption("zone-width", "PIXELS", "Width of each image zone.", DEFAULT_ZONE_WIDTH);
        zoneHeight = new IntegerOption("zone-height", "PIXELS", "Height of each image zone.", DEFAULT_ZONE_HEIGHT);
        algorithm = new ChoiceOption("algorithm", "NAME", "Triangulation method.", TriangulatorFactory.getMethods(),
            TriangulatorFactory.getDefaultMethod());
        triangles = new IntegerOption("triangles", "COUNT", "Approximate triangle count for refined and optimized.",
            RefinedTriangulator.DEFAULT_TRIANGLE_COUNT);
        edgeLength = new DoubleOption("edge-length", "LENGTH",
            "Desired edge length, instead of a triangle count (0 uses --triangles).", 0.0);
        output.setShortName('o');
        zoneWidth.setMinimum(1);
        zoneHeight.setMinimum(1);
        triangles.setMinimum(1);
        edgeLength.setMinimum(0.0);
        addOption(output);
        addOption(outputDirectory);
        addOption(zoneWidth);
        addOption(zoneHeight);
        addOption(algorithm);
        addOption(triangles);
        addOption(edgeLength);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("Triangulates the polygon of INPUT.polygon (by default "
            + "etc/polygons/example01.polygon) and draws the triangles in a PNG image.");
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    private static String baseNameOf(String path)
    {
        int slash = Math.max(path.lastIndexOf('/'), path.lastIndexOf('\\'));
        return slash == -1 ? path : path.substring(slash + 1);
    }

    private static boolean isNumber(String text)
    {
        for ( int i = 0; i < text.length(); ++i ) {
            char c = text.charAt(i);
            if ( c < '0' || c > '9' ) {
                return false;
            }
        }
        return !text.isEmpty();
    }

    /**
    The output of `example<number>.polygon` is `output<number>.png`.
    */
    private static String deriveOutputFileName(String inputFileName)
    {
        String baseName = baseNameOf(inputFileName);
        String prefix = "example";
        String suffix = ".polygon";

        if ( baseName.length() > prefix.length() + suffix.length() &&
             baseName.startsWith(prefix) && baseName.endsWith(suffix) ) {
            String number = baseName.substring(prefix.length(), baseName.length() - suffix.length());
            if ( isNumber(number) ) {
                return "output" + number + ".png";
            }
        }
        return "output.png";
    }

    /**
    An absolute file name does not depend on the directory.
    */
    private static String resolve(String directory, String fileName)
    {
        if ( directory.isEmpty() || fileName.startsWith("/") ) {
            return fileName;
        }
        return directory.endsWith("/") ? directory + fileName : directory + "/" + fileName;
    }

    /**
    The settings of a parse that succeeded, with the input file of its
    operand
    */
    public CommandLineOptions toCommandLineOptions(CommandLineParseResult result)
    {
        final String inputFileName = result.getOperandCount() > 0 ? result.getOperand(0) : DEFAULT_INPUT_FILE;
        String outputFileName = output.hasValue() ? output.getValue() : "";
        String directory = outputDirectory.hasValue() ? outputDirectory.getValue() : "";
        if ( outputFileName.isEmpty() ) {
            outputFileName = deriveOutputFileName(inputFileName);
            if ( directory.isEmpty() ) {
                directory = DEFAULT_OUTPUT_DIRECTORY;
            }
        }
        return new CommandLineOptions(inputFileName, resolve(directory, outputFileName), directory,
            zoneWidth.getValue(), zoneHeight.getValue(), algorithm.getChoiceName(algorithm.getValue()),
            edgeLength.getValue(), triangles.getValue());
    }
}
