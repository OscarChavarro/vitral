#include "options/CommandLineOptions.h"

CommandLineOptions::CommandLineOptions(const String& inputName, const String& outputName,
    const String& directory, int width, int height,
    const String& algorithm, double desiredEdgeLength, int desiredTriangleCount, BOOLEAN isHelpRequested)
    : inputFileName(inputName)
    , outputFileName(outputName)
    , outputDirectory(directory)
    , zoneWidth(width)
    , zoneHeight(height)
    , algorithmName(algorithm)
    , edgeLength(desiredEdgeLength)
    , triangleCount(desiredTriangleCount)
    , showHelp(isHelpRequested)
{
}

PolygonModel
CommandLineOptions::toPolygonModel(const Polygon2D& polygon2D) const
{
    return PolygonModel(polygon2D, inputFileName, outputFileName, zoneWidth, zoneHeight);
}

const String&
CommandLineOptions::getInputFileName() const
{
    return inputFileName;
}

const String&
CommandLineOptions::getOutputFileName() const
{
    return outputFileName;
}

const String&
CommandLineOptions::getOutputDirectory() const
{
    return outputDirectory;
}

int
CommandLineOptions::getZoneWidth() const
{
    return zoneWidth;
}

int
CommandLineOptions::getZoneHeight() const
{
    return zoneHeight;
}

const String&
CommandLineOptions::getAlgorithmName() const
{
    return algorithmName;
}

double
CommandLineOptions::getEdgeLength() const
{
    return edgeLength;
}

int
CommandLineOptions::getTriangleCount() const
{
    return triangleCount;
}

BOOLEAN
CommandLineOptions::shouldShowHelp() const
{
    return showHelp;
}
