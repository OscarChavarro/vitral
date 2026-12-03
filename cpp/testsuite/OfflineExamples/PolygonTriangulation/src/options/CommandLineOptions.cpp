#include "options/CommandLineOptions.h"

CommandLineOptions::CommandLineOptions(const java::String& inputFileName, const java::String& outputFileName,
    const java::String& outputDirectory, int zoneWidth, int zoneHeight,
    const java::String& algorithmName, double edgeLength, int triangleCount, bool showHelp)
    : inputFileName(inputFileName)
    , outputFileName(outputFileName)
    , outputDirectory(outputDirectory)
    , zoneWidth(zoneWidth)
    , zoneHeight(zoneHeight)
    , algorithmName(algorithmName)
    , edgeLength(edgeLength)
    , triangleCount(triangleCount)
    , showHelp(showHelp)
{
}

PolygonModel
CommandLineOptions::toPolygonModel(const Polygon2D& polygon2D) const
{
    return PolygonModel(polygon2D, inputFileName, outputFileName, zoneWidth, zoneHeight);
}

const java::String&
CommandLineOptions::getInputFileName() const
{
    return inputFileName;
}

const java::String&
CommandLineOptions::getOutputFileName() const
{
    return outputFileName;
}

const java::String&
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

const java::String&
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

bool
CommandLineOptions::shouldShowHelp() const
{
    return showHelp;
}
