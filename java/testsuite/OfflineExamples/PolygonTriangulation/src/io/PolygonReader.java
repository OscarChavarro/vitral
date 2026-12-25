package io;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.StringTokenizer;

import common.ErrorReporter;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

public class PolygonReader
{
    private static void failReading(String fileName, String reason)
    {
        ErrorReporter.fail("failReading", reason + fileName);
    }

    private static int readInt(StringTokenizer input, String fileName, String reason)
    {
        int value = 0;
        try {
            value = Integer.parseInt(input.hasMoreTokens() ? input.nextToken() : "");
        }
        catch ( NumberFormatException exception ) {
            failReading(fileName, reason);
        }
        return value;
    }

    private static double readDouble(StringTokenizer input, String fileName, String reason)
    {
        double value = 0.0;
        try {
            value = Double.parseDouble(input.hasMoreTokens() ? input.nextToken() : "");
        }
        catch ( NumberFormatException exception ) {
            failReading(fileName, reason);
        }
        return value;
    }

    private static void readContours(StringTokenizer input, String fileName, Polygon2D polygon)
    {
        int contourCount = readInt(input, fileName, "Invalid or missing contour count in polygon file: ");

        for ( int contourIndex = 0; contourIndex < contourCount; ++contourIndex ) {
            // A new polygon already has its first loop
            if ( contourIndex > 0 ) {
                polygon.nextLoop();
            }
            int pointCount = readInt(input, fileName, "Invalid or missing point count in polygon file: ");
            for ( int pointIndex = 0; pointIndex < pointCount; ++pointIndex ) {
                String reason = "Invalid or missing coordinate data in polygon file: ";
                double x = readDouble(input, fileName, reason);
                double y = readDouble(input, fileName, reason);
                polygon.addVertex(x, y);
            }
        }
    }

    private static void readConstraints(StringTokenizer input, String fileName,
        TriangulationConstraints constraints)
    {
        String section = input.hasMoreTokens() ? input.nextToken() : null;
        if ( section != null && section.equals("segments") ) {
            int segmentCount = readInt(input, fileName, "Invalid or missing segment count in polygon file: ");
            for ( int i = 0; i < segmentCount; ++i ) {
                String reason = "Invalid or missing segment data in polygon file: ";
                double x0 = readDouble(input, fileName, reason);
                double y0 = readDouble(input, fileName, reason);
                double x1 = readDouble(input, fileName, reason);
                double y1 = readDouble(input, fileName, reason);
                constraints.addSegment(x0, y0, x1, y1);
            }
            section = input.hasMoreTokens() ? input.nextToken() : null;
        }
        if ( section != null && section.equals("points") ) {
            int pointCount = readInt(input, fileName, "Invalid or missing point count in polygon file: ");
            for ( int i = 0; i < pointCount; ++i ) {
                String reason = "Invalid or missing point data in polygon file: ";
                double x = readDouble(input, fileName, reason);
                double y = readDouble(input, fileName, reason);
                constraints.addPoint(x, y);
            }
            section = input.hasMoreTokens() ? input.nextToken() : null;
        }
        if ( section != null ) {
            failReading(fileName, "Unknown section in polygon file: ");
        }
    }

    /**
    Adds the contours of the file to the polygon, which must be new, and its
    constraints, if it has any, to the constraints, which must be empty. After
    the contours, an optional section `segments N` has N lines `x0 y0 x1 y1`,
    and an optional section `points M` has M lines `x y`, in that order.
    Throws a VSDKFatalException if the file can not be read.
    */
    public static void read(String fileName, Polygon2D polygon, TriangulationConstraints constraints)
    {
        String contents = "";
        try {
            contents = Files.readString(Path.of(fileName));
        }
        catch ( IOException exception ) {
            ErrorReporter.fail("read", "failed reading polygon file: " + fileName);
        }
        StringTokenizer input = new StringTokenizer(contents);
        readContours(input, fileName, polygon);
        readConstraints(input, fileName, constraints);

        if ( polygon.getLoops().size() > 0 && polygon.getLoops().get(0).getVertices().size() == 0 ) {
            polygon.getLoops().remove(0);
        }
    }
}
