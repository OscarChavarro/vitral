package options;

import java.util.List;

import common.ErrorReporter;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement.RefinedTriangulator;

public class CommandLineParser
{
    // Relative to the directory of this program, where it is meant to be run.
    private static final String DEFAULT_INPUT_FILE =
        "../../../../etc/polygons/example01.polygon";
    private static final String DEFAULT_OUTPUT_DIRECTORY = "output";
    private static final int DEFAULT_ZONE_WIDTH = 512;
    private static final int DEFAULT_ZONE_HEIGHT = 512;

    private static String requireValue(String[] args, int index, String option)
    {
        if ( index >= args.length ) {
            ErrorReporter.fail("requireValue", "Missing value for " + option);
        }
        return args[index];
    }

    private static int parsePositiveInt(String value, String option)
    {
        int parsed = 0;
        try {
            parsed = Integer.parseInt(value);
        }
        catch ( NumberFormatException exception ) {
            // Reported below, as the numbers that are not positive
        }
        if ( parsed <= 0 ) {
            ErrorReporter.fail("parsePositiveInt", option + " must be a positive integer: " + value);
        }
        return parsed;
    }

    private static double parsePositiveDouble(String value, String option)
    {
        double parsed = 0.0;
        try {
            parsed = Double.parseDouble(value);
        }
        catch ( NumberFormatException exception ) {
            // Reported below, as the numbers that are not positive
        }
        if ( !Double.isFinite(parsed) || parsed <= 0.0 ) {
            ErrorReporter.fail("parsePositiveDouble", option + " must be a positive number: " + value);
        }
        return parsed;
    }

    private static String parseAlgorithmName(String value)
    {
        if ( !TriangulatorFactory.names().contains(value) ) {
            ErrorReporter.fail("parseAlgorithmName", "Unknown triangulation algorithm: " + value);
        }
        return value;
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
    Throws a VSDKFatalException if the arguments are not valid.
    */
    public static CommandLineOptions parse(String[] args)
    {
        String inputFileName = DEFAULT_INPUT_FILE;
        String outputFileName = "";
        String outputDirectory = "";
        int zoneWidth = DEFAULT_ZONE_WIDTH;
        int zoneHeight = DEFAULT_ZONE_HEIGHT;
        String algorithmName = TriangulatorFactory.DEFAULT_NAME;
        double edgeLength = 0.0;
        int triangleCount = RefinedTriangulator.DEFAULT_TRIANGLE_COUNT;
        boolean showHelp = false;
        int positionalIndex = 0;

        for ( int i = 0; i < args.length; ++i ) {
            String argument = args[i];

            if ( argument.equals("--help") || argument.equals("-h") ) {
                showHelp = true;
            }
            else if ( argument.equals("--input") || argument.equals("-i") ) {
                inputFileName = requireValue(args, ++i, argument);
            }
            else if ( argument.equals("--output") || argument.equals("-o") ) {
                outputFileName = requireValue(args, ++i, argument);
            }
            else if ( argument.equals("--output-dir") || argument.equals("-d") ) {
                outputDirectory = requireValue(args, ++i, argument);
            }
            else if ( argument.equals("--zone-width") ) {
                zoneWidth = parsePositiveInt(requireValue(args, ++i, argument), argument);
            }
            else if ( argument.equals("--zone-height") ) {
                zoneHeight = parsePositiveInt(requireValue(args, ++i, argument), argument);
            }
            else if ( argument.equals("--algorithm") || argument.equals("-a") ) {
                algorithmName = parseAlgorithmName(requireValue(args, ++i, argument));
            }
            else if ( argument.equals("--triangles") || argument.equals("-t") ) {
                triangleCount = parsePositiveInt(requireValue(args, ++i, argument), argument);
            }
            else if ( argument.equals("--edge-length") || argument.equals("-e") ) {
                edgeLength = parsePositiveDouble(requireValue(args, ++i, argument), argument);
            }
            else if ( !argument.isEmpty() && argument.charAt(0) == '-' ) {
                ErrorReporter.fail("parse", "Unknown option: " + argument);
            }
            else {
                if ( positionalIndex == 0 ) {
                    inputFileName = argument;
                }
                else if ( positionalIndex == 1 ) {
                    outputFileName = argument;
                }
                else {
                    ErrorReporter.fail("parse", "Unexpected positional argument: " + argument);
                }
                positionalIndex++;
            }
        }

        if ( outputFileName.isEmpty() ) {
            outputFileName = deriveOutputFileName(inputFileName);
            if ( outputDirectory.isEmpty() ) {
                outputDirectory = DEFAULT_OUTPUT_DIRECTORY;
            }
        }

        return new CommandLineOptions(inputFileName, resolve(outputDirectory, outputFileName), outputDirectory,
            zoneWidth, zoneHeight, algorithmName, edgeLength, triangleCount, showHelp);
    }

    public static void printUsage()
    {
        System.out.print("Usage: PolygonTriangulation [options] [input_file] [output_file]\n");
        System.out.print("Options:\n");
        System.out.print("  --input, -i <file>       Polygon input file (.polygon)\n");
        System.out.print("  --output, -o <file>      PNG output file\n");
        System.out.print("  --output-dir, -d <dir>   Directory of the output file, created if needed\n");
        System.out.print("                           (default " + DEFAULT_OUTPUT_DIRECTORY +
            ", unless an output file is given)\n");
        System.out.print("  --zone-width <pixels>    Width of each image zone (default " + DEFAULT_ZONE_WIDTH + ")\n");
        System.out.print("  --zone-height <pixels>   Height of each image zone (default " + DEFAULT_ZONE_HEIGHT + ")\n");
        System.out.print("  --algorithm, -a <name>   One of:");
        List<String> algorithmNames = TriangulatorFactory.names();
        for ( int i = 0; i < algorithmNames.size(); ++i ) {
            System.out.print(" " + algorithmNames.get(i));
        }
        System.out.print(" (default " + TriangulatorFactory.DEFAULT_NAME + ")\n");
        System.out.print("  --triangles, -t <count>  Approximate triangle count for refined and optimized (default " +
            RefinedTriangulator.DEFAULT_TRIANGLE_COUNT + ")\n");
        System.out.print("  --edge-length, -e <len>  Desired edge length, instead of a triangle count\n");
        System.out.print("  --help, -h               Show this help\n");
    }
}
