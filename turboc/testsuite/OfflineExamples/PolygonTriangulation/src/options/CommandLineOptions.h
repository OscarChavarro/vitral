#ifndef __COMMAND_LINE_OPTIONS__
#define __COMMAND_LINE_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "model/PolygonModel.h"

class Polygon2D;
class TriangulationConstraints;

/**
Immutable options chosen by the user. `PolygonTriangulationOptions` creates them.
*/
class CommandLineOptions {
  private:
    const String inputFileName;
    const String outputFileName;
    const String outputDirectory;
    const int zoneWidth;
    const int zoneHeight;
    const String algorithmName;
    const double edgeLength;
    const int triangleCount;

  public:
    CommandLineOptions(const String& inputName, const String& outputName,
        const String& directory, int width, int height,
        const String& algorithm, double desiredEdgeLength, int desiredTriangleCount);

    PolygonModel toPolygonModel(const Polygon2D& polygon2D,
        const TriangulationConstraints& constraints) const;

    const String& getInputFileName() const;

    /// It already includes the output directory.
    const String& getOutputFileName() const;

    /// Empty if the directory of the output file must already exist.
    const String& getOutputDirectory() const;

    int getZoneWidth() const;
    int getZoneHeight() const;

    /// One of the names of `TriangulatorFactory`.
    const String& getAlgorithmName() const;

    /// Zero to use the triangle count.
    double getEdgeLength() const;
    int getTriangleCount() const;
};

#endif
