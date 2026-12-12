#ifndef __COMMAND_LINE_OPTIONS__
#define __COMMAND_LINE_OPTIONS__

#include "java/lang/String.h"
#include "model/PolygonModel.h"

class Polygon2D;
class TriangulationConstraints;

/**
Immutable options chosen by the user. `PolygonTriangulationOptions` creates them.
*/
class CommandLineOptions {
  private:
    const java::String inputFileName;
    const java::String outputFileName;
    const java::String outputDirectory;
    const int zoneWidth;
    const int zoneHeight;
    const java::String algorithmName;
    const double edgeLength;
    const int triangleCount;

  public:
    CommandLineOptions(const java::String& inputFileName, const java::String& outputFileName,
        const java::String& outputDirectory, int zoneWidth, int zoneHeight,
        const java::String& algorithmName, double edgeLength, int triangleCount);

    PolygonModel toPolygonModel(const Polygon2D& polygon2D,
        const TriangulationConstraints& constraints) const;

    const java::String& getInputFileName() const;

    /// It already includes the output directory.
    const java::String& getOutputFileName() const;

    /// Empty if the directory of the output file must already exist.
    const java::String& getOutputDirectory() const;

    int getZoneWidth() const;
    int getZoneHeight() const;

    /// One of the names of `TriangulatorFactory`.
    const java::String& getAlgorithmName() const;

    /// Zero to use the triangle count.
    double getEdgeLength() const;
    int getTriangleCount() const;
};

#endif
