package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation;

import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Scanner;
import java.util.StringTokenizer;

import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

/**
Example polygons of the repository, in `etc/polygons`.
*/
class PolygonTestFiles
{
    private static File openFile(String fileName)
    {
        return new File(vitralRepositoryRoot() + "/etc/polygons/" + fileName);
    }

    /**
    Names without extension. The examples are numbered from 1, without gaps.
    */
    static ArrayList<String> names()
    {
        ArrayList<String> names = new ArrayList<>();
        while ( true ) {
            String name = String.format("example%02d", names.size() + 1);
            if ( !openFile(name + ".polygon").canRead() ) {
                return names;
            }
            names.add(name);
        }
    }

    /**
    Names of the examples that the monotone decomposition and the ear clipping do not
    support. Each line of the file is the name of an example, and the reason.
    */
    static ArrayList<String> monotoneExclusions()
    {
        ArrayList<String> names = new ArrayList<>();
        try ( Scanner input = new Scanner(openFile("monotoneExclusions.txt"), "UTF-8") ) {
            while ( input.hasNext() ) {
                names.add(input.next());
                input.nextLine();
            }
        }
        catch ( FileNotFoundException exception ) {
            return names;
        }
        return names;
    }

    /**
    Names of the examples whose constraints the method does not support. Each line of
    the file is the name of an example, the methods separated by commas, and the reason.
    */
    static ArrayList<String> constraintExclusions(String method)
    {
        ArrayList<String> names = new ArrayList<>();
        try ( Scanner input = new Scanner(openFile("constraintExclusions.txt"), "UTF-8") ) {
            while ( input.hasNext() ) {
                String name = input.next();
                if ( !input.hasNext() ) {
                    break;
                }
                String methods = input.next();
                input.nextLine();
                if ( ("," + methods + ",").indexOf("," + method + ",") >= 0 ) {
                    names.add(name);
                }
            }
        }
        catch ( FileNotFoundException exception ) {
            return names;
        }
        return names;
    }

    private static boolean readContours(StringTokenizer input, Polygon2D polygon)
    {
        if ( !input.hasMoreTokens() ) {
            return false;
        }
        int contourCount = Integer.parseInt(input.nextToken());
        for ( int i = 0; i < contourCount; ++i ) {
            // A new polygon already has its first loop
            if ( i > 0 ) {
                polygon.nextLoop();
            }
            if ( !input.hasMoreTokens() ) {
                return false;
            }
            int vertexCount = Integer.parseInt(input.nextToken());
            for ( int j = 0; j < vertexCount; ++j ) {
                if ( input.countTokens() < 2 ) {
                    return false;
                }
                double x = Double.parseDouble(input.nextToken());
                double y = Double.parseDouble(input.nextToken());
                polygon.addVertex(x, y);
            }
        }
        return true;
    }

    /**
    Optional sections after the contours: `segments N` with N lines `x0 y0 x1 y1`, and
    `points M` with M lines `x y`.
    */
    private static boolean readConstraints(StringTokenizer input, TriangulationConstraints constraints)
    {
        String section = input.hasMoreTokens() ? input.nextToken() : null;
        if ( section != null && section.equals("segments") ) {
            if ( !input.hasMoreTokens() ) {
                return false;
            }
            int count = Integer.parseInt(input.nextToken());
            for ( int i = 0; i < count; ++i ) {
                if ( input.countTokens() < 4 ) {
                    return false;
                }
                double x0 = Double.parseDouble(input.nextToken());
                double y0 = Double.parseDouble(input.nextToken());
                double x1 = Double.parseDouble(input.nextToken());
                double y1 = Double.parseDouble(input.nextToken());
                constraints.addSegment(x0, y0, x1, y1);
            }
            section = input.hasMoreTokens() ? input.nextToken() : null;
        }
        if ( section != null && section.equals("points") ) {
            if ( !input.hasMoreTokens() ) {
                return false;
            }
            int count = Integer.parseInt(input.nextToken());
            for ( int i = 0; i < count; ++i ) {
                if ( input.countTokens() < 2 ) {
                    return false;
                }
                double x = Double.parseDouble(input.nextToken());
                double y = Double.parseDouble(input.nextToken());
                constraints.addPoint(x, y);
            }
            section = input.hasMoreTokens() ? input.nextToken() : null;
        }
        return section == null;
    }

    /**
    The same as `read(name, polygon)`, and adds the constraints of the example, if it
    has any, to the constraints, which must be empty.
    */
    static boolean read(String name, Polygon2D polygon, TriangulationConstraints constraints)
    {
        try {
            String contents = Files.readString(openFile(name + ".polygon").toPath());
            StringTokenizer input = new StringTokenizer(contents);
            return readContours(input, polygon) && readConstraints(input, constraints);
        }
        catch ( IOException | NumberFormatException exception ) {
            return false;
        }
    }

    /**
    Adds the contours of the example to the polygon, which must be new. Returns false
    if the file can not be read.
    */
    static boolean read(String name, Polygon2D polygon)
    {
        try {
            String contents = Files.readString(openFile(name + ".polygon").toPath());
            return readContours(new StringTokenizer(contents), polygon);
        }
        catch ( IOException | NumberFormatException exception ) {
            return false;
        }
    }
}
