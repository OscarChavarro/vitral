#include <cstdio>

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

java::String
CommandLineParser::requireValue(int argc, char* argv[], int index, const java::String& option)
{
    if (index >= argc) {
        ErrorReporter::fail("requireValue", java::String("Missing value for ").concat(option));
    }
    return java::String(argv[index]);
}

int
CommandLineParser::parsePositiveInt(const java::String& value, const java::String& option)
{
    int parsed = 0;
    try {
        parsed = java::Integer::parseInt(value);
    }
    catch (const java::NumberFormatException&) {
        // Reported below, as the numbers that are not positive
    }
    if (parsed <= 0) {
        ErrorReporter::fail("parsePositiveInt",
            java::String(option).concat(" must be a positive integer: ").concat(value));
    }
    return parsed;
}

double
CommandLineParser::parsePositiveDouble(const java::String& value, const java::String& option)
{
    double parsed = 0.0;
    try {
        parsed = java::Double::parseDouble(value);
    }
    catch (const java::NumberFormatException&) {
        // Reported below, as the numbers that are not positive
    }
    if (!java::Double::isFinite(parsed) || parsed <= 0.0) {
        ErrorReporter::fail("parsePositiveDouble",
            java::String(option).concat(" must be a positive number: ").concat(value));
    }
    return parsed;
}

java::String
CommandLineParser::parseAlgorithmName(const java::String& value)
{
    if (!TriangulatorFactory::names().contains(value)) {
        ErrorReporter::fail("parseAlgorithmName", java::String("Unknown triangulation algorithm: ").concat(value));
    }
    return value;
}

java::String
CommandLineParser::baseNameOf(const java::String& path)
{
    const int slash = java::Math::max(path.lastIndexOf('/'), path.lastIndexOf('\\'));
    return slash == -1 ? path : path.substring(slash + 1);
}

bool
CommandLineParser::isNumber(const java::String& text)
{
    for (int i = 0; i < text.length(); ++i) {
        const char c = text.charAt(i);
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return !text.isEmpty();
}

/**
The output of `example<number>.polygon` is `output<number>.png`.
*/
java::String
CommandLineParser::deriveOutputFileName(const java::String& inputFileName)
{
    const java::String baseName = baseNameOf(inputFileName);
    const java::String prefix = "example";
    const java::String suffix = ".polygon";

    if (baseName.length() > prefix.length() + suffix.length() &&
        baseName.startsWith(prefix.c_str()) && baseName.endsWith(suffix)) {
        const java::String number =
            baseName.substring(prefix.length(), baseName.length() - suffix.length());
        if (isNumber(number)) {
            return java::String("output").concat(number).concat(".png");
        }
    }
    return java::String("output.png");
}

/**
An absolute file name does not depend on the directory.
*/
java::String
CommandLineParser::resolve(const java::String& directory, const java::String& fileName)
{
    if (directory.isEmpty() || fileName.startsWith("/")) {
        return fileName;
    }
    return directory.endsWith("/") ? directory + fileName : directory + "/" + fileName;
}

CommandLineOptions
CommandLineParser::parse(int argc, char* argv[])
{
    java::String inputFileName = DEFAULT_INPUT_FILE;
    java::String outputFileName;
    java::String outputDirectory;
    int zoneWidth = DEFAULT_ZONE_WIDTH;
    int zoneHeight = DEFAULT_ZONE_HEIGHT;
    java::String algorithmName = TriangulatorFactory::DEFAULT_NAME;
    double edgeLength = 0.0;
    int triangleCount = RefinedTriangulator::DEFAULT_TRIANGLE_COUNT;
    bool showHelp = false;
    int positionalIndex = 0;

    for (int i = 1; i < argc; ++i) {
        const java::String argument(argv[i]);

        if (argument.equals("--help") || argument.equals("-h")) {
            showHelp = true;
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
            ErrorReporter::fail("parse", java::String("Unknown option: ").concat(argument));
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
                    java::String("Unexpected positional argument: ").concat(argument));
            }
            positionalIndex++;
        }
    }

    if (outputFileName.isEmpty()) {
        outputFileName = deriveOutputFileName(inputFileName);
        if (outputDirectory.isEmpty()) {
            outputDirectory = DEFAULT_OUTPUT_DIRECTORY;
        }
    }

    return CommandLineOptions(inputFileName, resolve(outputDirectory, outputFileName), outputDirectory,
        zoneWidth, zoneHeight, algorithmName, edgeLength, triangleCount, showHelp);
}

void
CommandLineParser::printUsage()
{
    std::printf("Usage: PolygonTriangulation [options] [input_file] [output_file]\n");
    std::printf("Options:\n");
    std::printf("  --input, -i <file>       Polygon input file (.polygon)\n");
    std::printf("  --output, -o <file>      PNG output file\n");
    std::printf("  --output-dir, -d <dir>   Directory of the output file, created if needed\n");
    std::printf("                           (default %s, unless an output file is given)\n", DEFAULT_OUTPUT_DIRECTORY);
    std::printf("  --zone-width <pixels>    Width of each image zone (default %d)\n", DEFAULT_ZONE_WIDTH);
    std::printf("  --zone-height <pixels>   Height of each image zone (default %d)\n", DEFAULT_ZONE_HEIGHT);
    std::printf("  --algorithm, -a <name>   One of:");
    const java::ArrayList<java::String> algorithmNames = TriangulatorFactory::names();
    for (long int i = 0; i < algorithmNames.size(); ++i) {
        std::printf(" %s", algorithmNames.get(i).c_str());
    }
    std::printf(" (default %s)\n", TriangulatorFactory::DEFAULT_NAME);
    std::printf("  --triangles, -t <count>  Approximate triangle count for refined and optimized (default %d)\n",
        RefinedTriangulator::DEFAULT_TRIANGLE_COUNT);
    std::printf("  --edge-length, -e <len>  Desired edge length, instead of a triangle count\n");
    std::printf("  --help, -h               Show this help\n");
}
