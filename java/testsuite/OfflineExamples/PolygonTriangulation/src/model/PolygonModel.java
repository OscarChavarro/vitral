package model;

import java.util.Objects;

import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Immutable description of the work to do: the polygon to triangulate, its
constraints, and the image with two zones of the same size where it is drawn.
*/
public class PolygonModel
{
    private final Polygon2D polygon2D;
    private final TriangulationConstraints constraints;
    private final String inputFileName;
    private final String outputFileName;
    private final int zoneWidth;
    private final int zoneHeight;

    public PolygonModel(Polygon2D polygon2D, TriangulationConstraints constraints,
            String inputFileName, String outputFileName, int zoneWidth, int zoneHeight)
    {
        this.polygon2D = Objects.requireNonNull(polygon2D, "polygon2D");
        this.constraints = Objects.requireNonNull(constraints, "constraints");
        this.inputFileName = Objects.requireNonNull(inputFileName, "inputFileName");
        this.outputFileName = Objects.requireNonNull(outputFileName, "outputFileName");
        this.zoneWidth = zoneWidth;
        this.zoneHeight = zoneHeight;
    }

    public Polygon2D getPolygon2D()
    {
        return polygon2D;
    }

    public TriangulationConstraints getConstraints()
    {
        return constraints;
    }

    public String getInputFileName()
    {
        return inputFileName;
    }

    public String getOutputFileName()
    {
        return outputFileName;
    }

    public int getZoneWidth()
    {
        return zoneWidth;
    }

    public int getZoneHeight()
    {
        return zoneHeight;
    }

    public int getImageWidth()
    {
        return zoneWidth * 2;
    }

    public int getImageHeight()
    {
        return zoneHeight;
    }
}
