//= References:                                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

// Basic JDK classes
import java.io.File;

// VSDK classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.render.raster.Rasterizer2D;
import vsdk.toolkit.io.image.ImagePersistence;

/**
Draws with the 2D rasterizer the drawing that `--mode` selects (formerly
the LineTest, PolygonTest and SmoothPolygonTest programs) and writes it as
a PNG image.
*/
public class Rasterizer2DExample
{
    private static void writeImage(RGBImageUncompressed img, String outputFileName)
    {
        ImagePersistence.exportPNG(new File(outputFileName), img);
        System.out.println("Resulting image has been written to \"" + outputFileName + "\"");
    }

    private static void runLineTest(String outputFileName, int outputWidth, int outputHeight)
    {
        RGBImageUncompressed img = new RGBImageUncompressed();
        RGBPixel color = new RGBPixel();

        color.r = -1;
        color.g = 0;
        color.b = 0;
        img.init(outputWidth, outputHeight);

        int x;
        int y;
        double a;

        for ( a = 0; a < 360.0; a += 15.0 ) {
            x = 320 + (int)(200.0*Math.cos(Math.toRadians(a)));
            y = 240 + (int)(200.0*Math.sin(Math.toRadians(a)));
            Rasterizer2D.drawLine(img, 320, 240, x, y, color);
        }
        writeImage(img, outputFileName);
    }

    private static void runPolygonTest(String outputFileName, int outputWidth, int outputHeight)
    {
        RGBImageUncompressed img = new RGBImageUncompressed();
        RGBPixel fillcolor = new RGBPixel();
        RGBPixel bordercolor = new RGBPixel();

        fillcolor.r = -1;
        fillcolor.g = 0;
        fillcolor.b = 0;

        bordercolor.r = -1;
        bordercolor.g = -1;
        bordercolor.b = 0;

        img.init(outputWidth, outputHeight);

        Polygon2D pol = new Polygon2D();

        pol.addVertex(70, 50);
        pol.addVertex(400, 200);
        pol.addVertex(100, 300);
        pol.nextLoop();
        pol.addVertex(120, 150);
        pol.addVertex(250, 150);
        pol.addVertex(230, 220);

        Rasterizer2D.fillPolygon(img, pol, fillcolor);
        Rasterizer2D.drawPolygon(img, pol, bordercolor);
        writeImage(img, outputFileName);
    }

    private static void runSmoothPolygonTest(String outputFileName, int outputWidth, int outputHeight)
    {
        RGBImageUncompressed img = new RGBImageUncompressed();
        RGBPixel bordercolor = new RGBPixel();

        bordercolor.r = -1;
        bordercolor.g = -1;
        bordercolor.b = 0;

        img.init(outputWidth, outputHeight);
        img.createTestPattern();

        Polygon2D pol = new Polygon2D();

        pol.addVertex(70, 50, 1.0, 0.0, 0.0);
        pol.addVertex(400, 200, 0.0, 1.0, 0.0);
        pol.addVertex(100, 300, 0.0, 0.0, 1.0);
        pol.nextLoop();
        pol.addVertex(120, 150, 1.0, 1.0, 0.0);
        pol.addVertex(250, 150, 0.0, 1.0, 1.0);
        pol.addVertex(230, 220, 1.0, 0.0, 1.0);

        Rasterizer2D.fillSmoothPolygon(img, pol);
        Rasterizer2D.drawPolygon(img, pol, bordercolor);
        writeImage(img, outputFileName);
    }

    public static void main(String[] args)
    {
        Rasterizer2DOptions options = new Rasterizer2DOptions();
        CommandLineParser parser = new CommandLineParser("Rasterizer2DExample", "[options]");
        options.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }

        final String outputFileName = options.getOutputFile();
        final int outputWidth = options.getWidth();
        final int outputHeight = options.getHeight();
        switch ( options.getMode() ) {
          case POLYGON:
            runPolygonTest(outputFileName, outputWidth, outputHeight);
            break;
          case SMOOTH:
            runSmoothPolygonTest(outputFileName, outputWidth, outputHeight);
            break;
          case LINE:
          default:
            runLineTest(outputFileName, outputWidth, outputHeight);
            break;
        }
    }
}
