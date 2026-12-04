package io;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.StringTokenizer;

import common.ErrorReporter;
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

    /**
    Adds the contours of the file to the polygon, which must be new. Throws a
    VSDKFatalException if the file can not be read.
    */
    public static void read(String fileName, Polygon2D polygon)
    {
        String contents = "";
        try {
            contents = Files.readString(Path.of(fileName));
        }
        catch ( IOException exception ) {
            ErrorReporter.fail("read", "failed reading polygon file: " + fileName);
        }
        readContours(new StringTokenizer(contents), fileName, polygon);

        if ( polygon.loops.size() > 0 && polygon.loops.get(0).vertices.size() == 0 ) {
            polygon.loops.remove(0);
        }
    }
}
