#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.h"
#include "options/PolygonTriangulationOptions.h"
#include "options/TriangulatorFactory.h"

const char* const PolygonTriangulationOptions::DEFAULT_INPUT_FILE = "../../../../etc/polygons/example01.polygon";
const char* const PolygonTriangulationOptions::DEFAULT_OUTPUT_DIRECTORY = "output";

PolygonTriangulationOptions::PolygonTriangulationOptions():
    CommandLineOptionGroup("triangulation", "Triangulation options"),
    output("output", "PNG output file; without it, output<N>.png for an input example<N>.polygon.", NULL),
    outputDirectory("output-dir", "DIR", "Directory of the output file, created if needed (output, unless an "
        "output file is given).", NULL),
    zoneWidth("zone-width", "PIXELS", "Width of each image zone.", DEFAULT_ZONE_WIDTH),
    zoneHeight("zone-height", "PIXELS", "Height of each image zone.", DEFAULT_ZONE_HEIGHT),
    algorithm("algorithm", "NAME", "Triangulation method.", TriangulatorFactory::getMethods(),
        TriangulatorFactory::getMethodCount(), TriangulatorFactory::getDefaultMethod()),
    triangles("triangles", "COUNT", "Approximate triangle count for refined and optimized.",
        RefinedTriangulator::DEFAULT_TRIANGLE_COUNT),
    edgeLength("edge-length", "LENGTH", "Desired edge length, instead of a triangle count (0 uses --triangles).",
        0.0)
{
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

void
PolygonTriangulationOptions::configure(CommandLineParser& parser)
{
    parser.setDescription("Triangulates the polygon of INPUT.polygon (by default "
        "etc/polygons/example01.polygon) and draws the triangles in a PNG image.");
    parser.setOperandCount(0, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

String
PolygonTriangulationOptions::baseNameOf(const String& path)
{
    const int slash = Math::max(path.lastIndexOf('/'), path.lastIndexOf('\\'));
    if (slash == -1) {
        return path;
    }
    return path.substring(slash + 1);
}

BOOLEAN
PolygonTriangulationOptions::isNumber(const String& text)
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
PolygonTriangulationOptions::deriveOutputFileName(const String& inputFileName)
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
PolygonTriangulationOptions::resolve(const String& directory, const String& fileName)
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
PolygonTriangulationOptions::toCommandLineOptions(const CommandLineParseResult& result) const
{
    String inputFileName(DEFAULT_INPUT_FILE);
    if (result.getOperandCount() > 0) {
        inputFileName = result.getOperand(0);
    }
    String outputFileName("");
    if (output.hasValue()) {
        outputFileName = output.getValue();
    }
    String directory("");
    if (outputDirectory.hasValue()) {
        directory = outputDirectory.getValue();
    }
    if (outputFileName.isEmpty()) {
        outputFileName = deriveOutputFileName(inputFileName);
        if (directory.isEmpty()) {
            directory = String(DEFAULT_OUTPUT_DIRECTORY);
        }
    }
    return CommandLineOptions(inputFileName, resolve(directory, outputFileName), directory,
        zoneWidth.getValue(), zoneHeight.getValue(), String(algorithm.getChoiceName(algorithm.getValue())),
        edgeLength.getValue(), triangles.getValue());
}
