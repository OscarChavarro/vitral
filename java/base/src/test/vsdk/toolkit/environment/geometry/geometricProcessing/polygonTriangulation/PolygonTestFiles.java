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
