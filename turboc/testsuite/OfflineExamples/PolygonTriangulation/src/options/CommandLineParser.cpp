#include <stdio.h>

#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/lang/Math.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "ErrorReporter.h"
#include "options/CommandLineParser.h"
#include "options/TriangulatorFactory.h"

const char* const CommandLineParser::DEFAULT_INPUT_FILE =
    "../../../../etc/polygons/example01.polygon";
const char* const CommandLineParser::DEFAULT_OUTPUT_DIRECTORY = "output";

String
CommandLineParser::requireValue(int argc, char* argv[], int index, const String& option)
{
    if (index >= argc) {
        ErrorReporter::fail("requireValue", String("Missing value for ").concat(option));
    }
    return String(argv[index]);
}

int
CommandLineParser::parsePositiveInt(const String& value, const String& option)
{
    int parsed = 0;
    try {
        parsed = Integer::parseInt(value);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const NumberFormatException&) {
        // Reported below, as the numbers that are not positive
    }
#endif
    if (parsed <= 0) {
        ErrorReporter::fail("parsePositiveInt",
            String(option).concat(" must be a positive integer: ").concat(value));
    }
    return parsed;
}

double
CommandLineParser::parsePositiveDouble(const String& value, const String& option)
{
    double parsed = 0.0;
    try {
        parsed = Double::parseDouble(value);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const NumberFormatException&) {
        // Reported below, as the numbers that are not positive
    }
#endif
    if (!Double::isFinite(parsed) || parsed <= 0.0) {
        ErrorReporter::fail("parsePositiveDouble",
            String(option).concat(" must be a positive number: ").concat(value));
    }
    return parsed;
}

String
CommandLineParser::parseAlgorithmName(const String& value)
{
    if (!TriangulatorFactory::names().contains(value)) {
        ErrorReporter::fail("parseAlgorithmName", String("Unknown triangulation algorithm: ").concat(value));
    }
    return value;
}

String
CommandLineParser::baseNameOf(const String& path)
{
    const int slash = Math::max(path.lastIndexOf('/'), path.lastIndexOf('\\'));
    if (slash == -1) {
        return path;
    }
    return path.substring(slash + 1);
}

BOOLEAN
CommandLineParser::isNumber(const String& text)
{
    for (int i = 0; i < text.length(); ++i) {
        const char c = text.charAt(i);
        if (c < '0' || c > '9') {
            return FALSE;
        }
    }
    return !text.isEmpty();
}

/**
The output of `example<number>.polygon` is `output<number>.png`.
*/
String
CommandLineParser::deriveOutputFileName(const String& inputFileName)
{
    const String baseName = baseNameOf(inputFileName);
    const String prefix("example");
    const String suffix(".polygon");

    if (baseName.length() > prefix.length() + suffix.length() &&
        baseName.startsWith(prefix.c_str()) && baseName.endsWith(suffix)) {
        const String number =
            baseName.substring(prefix.length(), baseName.length() - suffix.length());
        if (isNumber(number)) {
            return String("output").concat(number).concat(".png");
        }
    }
    return String("output.png");
}

/**
An absolute file name does not depend on the directory.
*/
String
CommandLineParser::resolve(const String& directory, const String& fileName)
{
    if (directory.isEmpty() || fileName.startsWith("/")) {
        return fileName;
    }
    if (directory.endsWith("/")) {
        return directory + fileName;
    }
    return directory + "/" + fileName;
}

CommandLineOptions
CommandLineParser::parse(int argc, char* argv[])
{
    String inputFileName = String(DEFAULT_INPUT_FILE);
    String outputFileName;
    String outputDirectory;
    int zoneWidth = DEFAULT_ZONE_WIDTH;
    int zoneHeight = DEFAULT_ZONE_HEIGHT;
    String algorithmName = String(TriangulatorFactory::DEFAULT_NAME);
    double edgeLength = 0.0;
    int triangleCount = RefinedTriangulator::DEFAULT_TRIANGLE_COUNT;
    BOOLEAN showHelp = FALSE;
    int positionalIndex = 0;

    for (int i = 1; i < argc; ++i) {
        const String argument(argv[i]);

        if (argument.equals("--help") || argument.equals("-h")) {
            showHelp = TRUE;
        }
        else if (argument.equals("--input") || argument.equals("-i")) {
            inputFileName = requireValue(argc, argv, ++i, argument);
        }
        else if (argument.equals("--output") || argument.equals("-o")) {
            outputFileName = requireValue(argc, argv, ++i, argument);
        }
        else if (argument.equals("--output-dir") || argument.equals("-d")) {
            outputDirectory = requireValue(argc, argv, ++i, argument);
        }
        else if (argument.equals("--zone-width")) {
            zoneWidth = parsePositiveInt(requireValue(argc, argv, ++i, argument), argument);
        }
        else if (argument.equals("--zone-height")) {
            zoneHeight = parsePositiveInt(requireValue(argc, argv, ++i, argument), argument);
        }
        else if (argument.equals("--algorithm") || argument.equals("-a")) {
            algorithmName = parseAlgorithmName(requireValue(argc, argv, ++i, argument));
        }
        else if (argument.equals("--triangles") || argument.equals("-t")) {
            triangleCount = parsePositiveInt(requireValue(argc, argv, ++i, argument), argument);
        }
        else if (argument.equals("--edge-length") || argument.equals("-e")) {
            edgeLength = parsePositiveDouble(requireValue(argc, argv, ++i, argument), argument);
        }
        else if (!argument.isEmpty() && argument.charAt(0) == '-') {
            ErrorReporter::fail("parse", String("Unknown option: ").concat(argument));
        }
        else {
            if (positionalIndex == 0) {
                inputFileName = argument;
            }
            else if (positionalIndex == 1) {
                outputFileName = argument;
            }
            else {
                ErrorReporter::fail("parse",
                    String("Unexpected positional argument: ").concat(argument));
            }
            positionalIndex++;
        }
    }

    if (outputFileName.isEmpty()) {
        outputFileName = deriveOutputFileName(inputFileName);
        if (outputDirectory.isEmpty()) {
            outputDirectory = String(DEFAULT_OUTPUT_DIRECTORY);
        }
    }

    return CommandLineOptions(inputFileName, resolve(outputDirectory, outputFileName), outputDirectory,
        zoneWidth, zoneHeight, algorithmName, edgeLength, triangleCount, showHelp);
}

void
CommandLineParser::printUsage()
{
    printf("Usage: PolygonTriangulation [options] [input_file] [output_file]\n");
    printf("Options:\n");
    printf("  --input, -i <file>       Polygon input file (.polygon)\n");
    printf("  --output, -o <file>      PNG output file\n");
    printf("  --output-dir, -d <dir>   Directory of the output file, created if needed\n");
    printf("                           (default %s, unless an output file is given)\n", DEFAULT_OUTPUT_DIRECTORY);
    printf("  --zone-width <pixels>    Width of each image zone (default %d)\n", (int)DEFAULT_ZONE_WIDTH);
    printf("  --zone-height <pixels>   Height of each image zone (default %d)\n", (int)DEFAULT_ZONE_HEIGHT);
    printf("  --algorithm, -a <name>   One of:");
    const ArrayList<String> algorithmNames = TriangulatorFactory::names();
    for (long int i = 0; i < algorithmNames.size(); ++i) {
        printf(" %s", algorithmNames.get(i).c_str());
    }
    printf(" (default %s)\n", TriangulatorFactory::DEFAULT_NAME);
    printf("  --triangles, -t <count>  Approximate triangle count for refined and optimized (default %d)\n",
        (int)RefinedTriangulator::DEFAULT_TRIANGLE_COUNT);
    printf("  --edge-length, -e <len>  Desired edge length, instead of a triangle count\n");
    printf("  --help, -h               Show this help\n");
}
