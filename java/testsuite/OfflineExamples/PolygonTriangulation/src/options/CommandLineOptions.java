package options;

import model.PolygonModel;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Immutable options chosen by the user. `PolygonTriangulationOptions` creates them.
*/
public class CommandLineOptions
{
    private final String inputFileName;
    private final String outputFileName;
    private final String outputDirectory;
    private final int zoneWidth;
    private final int zoneHeight;
    private final String algorithmName;
    private final double edgeLength;
    private final int triangleCount;

    public CommandLineOptions(String inputFileName, String outputFileName,
            String outputDirectory, int zoneWidth, int zoneHeight,
            String algorithmName, double edgeLength, int triangleCount)
    {
        this.inputFileName = inputFileName;
        this.outputFileName = outputFileName;
        this.outputDirectory = outputDirectory;
        this.zoneWidth = zoneWidth;
        this.zoneHeight = zoneHeight;
        this.algorithmName = algorithmName;
        this.edgeLength = edgeLength;
        this.triangleCount = triangleCount;
    }

    public PolygonModel toPolygonModel(Polygon2D polygon2D, TriangulationConstraints constraints)
    {
        return new PolygonModel(polygon2D, constraints, inputFileName, outputFileName,
            zoneWidth, zoneHeight);
    }

    public String getInputFileName()
    {
        return inputFileName;
    }

    /**
    It already includes the output directory.
    */
    public String getOutputFileName()
    {
        return outputFileName;
    }

    /**
    Empty if the directory of the output file must already exist.
    */
    public String getOutputDirectory()
    {
        return outputDirectory;
    }

    public int getZoneWidth()
    {
        return zoneWidth;
    }

    public int getZoneHeight()
    {
        return zoneHeight;
    }

    /**
    One of the names of `TriangulatorFactory`.
    */
    public String getAlgorithmName()
    {
        return algorithmName;
    }

    /**
    Zero to use the triangle count.
    */
    public double getEdgeLength()
    {
        return edgeLength;
    }

    public int getTriangleCount()
    {
        return triangleCount;
    }
}
