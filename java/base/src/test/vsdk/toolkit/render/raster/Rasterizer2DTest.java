package vsdk.toolkit.render.raster;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exact pixels of small images. A polygon covers the pixels whose integer
coordinates are inside it, with its left and top borders and without its right
and bottom ones, so polygons that share an edge cover each pixel once.
*/
class Rasterizer2DTest
{
    private static RGBPixel red()
    {
        RGBPixel p = new RGBPixel();
        p.setR((byte)255);
        return p;
    }

    private static RGBImageUncompressed imageOf(int width, int height)
    {
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);
        return image;
    }

    private static boolean isBlack(RGBPixel p)
    {
        return p.getR() == 0 && p.getG() == 0 && p.getB() == 0;
    }

    /** The image as text, a row after another: '#' for the drawn pixels. */
    private static String textOf(RGBImageUncompressed image)
    {
        StringBuilder text = new StringBuilder();
        for ( int y = 0; y < image.getYSize(); y++ ) {
            for ( int x = 0; x < image.getXSize(); x++ ) {
                text.append(isBlack(image.getPixelRgb(x, y)) ? '.' : '#');
            }
            text.append('\n');
        }
        return text.toString();
    }

    private static String lineOn(int width, int height, int x0, int y0, int x1, int y1)
    {
        RGBImageUncompressed image = imageOf(width, height);
        Rasterizer2D.drawLine(image, x0, y0, x1, y1, red());
        return textOf(image);
    }

    private static void addLoop(Polygon2D polygon, double... xy)
    {
        for ( int i = 0; i < xy.length; i += 2 ) {
            polygon.addVertex(xy[i], xy[i + 1]);
        }
    }

    private static String fillOn(int width, int height, double... xy)
    {
        RGBImageUncompressed image = imageOf(width, height);
        Polygon2D polygon = new Polygon2D();
        addLoop(polygon, xy);
        Rasterizer2D.fillPolygon(image, polygon, red());
        return textOf(image);
    }

    @Test
    void given_axisAlignedLines_when_drawnInBothDirections_then_bothEndsAreIncluded()
    {
        // Action / Assert
        String horizontal = "......\n.####.\n......\n";
        assertThat(lineOn(6, 3, 1, 1, 4, 1)).isEqualTo(horizontal);
        assertThat(lineOn(6, 3, 4, 1, 1, 1)).isEqualTo(horizontal);
        String vertical = "...\n.#.\n.#.\n.#.\n...\n";
        assertThat(lineOn(3, 5, 1, 1, 1, 3)).isEqualTo(vertical);
        assertThat(lineOn(3, 5, 1, 3, 1, 1)).isEqualTo(vertical);
    }

    @Test
    void given_slopedLines_when_drawnInBothDirections_then_onePixelPerStepOfTheLongestSide()
    {
        // Action / Assert: the shallow line has y = x / 2, truncated
        String shallow = "##...\n..##.\n....#\n";
        assertThat(lineOn(5, 3, 0, 0, 4, 2)).isEqualTo(shallow);
        assertThat(lineOn(5, 3, 4, 2, 0, 0)).isEqualTo(shallow);
        String steep = "#..\n#..\n.#.\n.#.\n..#\n";
        assertThat(lineOn(3, 5, 0, 0, 2, 4)).isEqualTo(steep);
        assertThat(lineOn(3, 5, 2, 4, 0, 0)).isEqualTo(steep);
    }

    @Test
    void given_linesThroughTheBorders_when_drawn_then_onlyTheirPixelsInTheImageAreSet()
    {
        // Action / Assert
        assertThat(lineOn(4, 3, -3, 1, 9, 1)).isEqualTo("....\n####\n....\n");
        assertThat(lineOn(4, 3, 9, 1, -3, 1)).isEqualTo("....\n####\n....\n");
        assertThat(lineOn(3, 2, 1, -5, 1, 7)).isEqualTo(".#.\n.#.\n");
        assertThat(lineOn(3, 2, 1, 7, 1, -5)).isEqualTo(".#.\n.#.\n");
        assertThat(lineOn(3, 2, 3, 0, 3, 1)).isEqualTo("...\n...\n");
        assertThat(lineOn(3, 2, 0, 2, 2, 2)).isEqualTo("...\n...\n");
    }

    @Test
    void given_squareContour_when_outlined_then_itIsClosedAndEmptyInside()
    {
        // 1. Arrange
        RGBImageUncompressed image = imageOf(6, 6);
        Polygon2D polygon = new Polygon2D();
        addLoop(polygon, 1, 1, 4, 1, 4, 4, 1, 4);
        polygon.nextLoop();
        polygon.addVertex(5, 5);

        // Action
        Rasterizer2D.drawPolygon(image, polygon, red());

        // Assert: the contour of a single vertex has no edges
        assertThat(textOf(image)).isEqualTo("......\n.####.\n.#..#.\n.#..#.\n.####.\n......\n");
    }

    @Test
    void given_convexPolygons_when_filled_then_rightAndBottomBordersAreNotCovered()
    {
        // Action / Assert
        String covered = ".....\n.###.\n.###.\n.....\n";
        assertThat(fillOn(5, 4, 1, 1, 4, 1, 4, 3, 1, 3)).isEqualTo(covered);
        assertThat(fillOn(5, 4, 1, 3, 4, 3, 4, 1, 1, 1)).isEqualTo(covered);
        assertThat(fillOn(4, 4, 0, 0, 4, 0, 0, 4)).isEqualTo("####\n###.\n##..\n#...\n");
        assertThat(fillOn(4, 4, 0.5, 0.5, 2.5, 0.5, 2.5, 2.5, 0.5, 2.5)).isEqualTo("....\n.##.\n.##.\n....\n");
        assertThat(fillOn(4, 3, 0, 1.2, 4, 1.2, 4, 1.8, 0, 1.8)).isEqualTo("....\n....\n....\n");
    }

    @Test
    void given_trianglesSharingAnEdge_when_filled_then_eachPixelIsCoveredByOneOfThem()
    {
        // 1. Arrange: a rectangle of 9 x 7 pixels, split by each diagonal
        double[][] triangles = {
            {0, 0, 9, 0, 9, 7}, {0, 0, 9, 7, 0, 7},
            {0, 0, 9, 0, 0, 7}, {9, 0, 9, 7, 0, 7}
        };

        for ( int split = 0; split < 4; split += 2 ) {
            // Action
            String first = fillOn(9, 7, triangles[split]);
            String second = fillOn(9, 7, triangles[split + 1]);

            // Assert
            for ( int i = 0; i < first.length(); i++ ) {
                if ( first.charAt(i) != '\n' ) {
                    assertThat(second.charAt(i)).as("split %d, pixel %d", split, i)
                        .isNotEqualTo(first.charAt(i));
                }
            }
        }
    }

    @Test
    void given_concavePolygonAndHole_when_filled_then_theyAreFilledByTheEvenOddRule()
    {
        // 1. Arrange
        RGBImageUncompressed image = imageOf(6, 6);
        Polygon2D ring = new Polygon2D();
        addLoop(ring, 0, 0, 6, 0, 6, 6, 0, 6);
        ring.nextLoop();
        addLoop(ring, 2, 2, 4, 2, 4, 4, 2, 4);
        ring.nextLoop();
        ring.addVertex(3, 3);

        // Action
        Rasterizer2D.fillPolygon(image, ring, red());

        // Assert
        assertThat(fillOn(6, 4, 0, 0, 2, 0, 2, 2, 4, 2, 4, 0, 6, 0, 6, 4, 0, 4))
            .isEqualTo("##..##\n##..##\n######\n######\n");
        assertThat(textOf(image)).isEqualTo("######\n######\n##..##\n##..##\n######\n######\n");
    }

    @Test
    void given_polygonsOverTheBorders_when_filled_then_onlyTheirPixelsInTheImageAreSet()
    {
        // 1. Arrange
        String empty = ".....\n.....\n.....\n";

        // Action / Assert
        assertThat(fillOn(5, 3, -3, -2, 3, -2, 3, 2, -3, 2)).isEqualTo("###..\n###..\n.....\n");
        assertThat(fillOn(5, 3, -9, -9, 9, -9, 9, 9, -9, 9)).isEqualTo("#####\n#####\n#####\n");
        assertThat(fillOn(5, 3, -5, 0, -1, 0, -1, 3, -5, 3)).isEqualTo(empty);
        assertThat(fillOn(5, 3, 5, 0, 8, 0, 8, 3, 5, 3)).isEqualTo(empty);
        assertThat(fillOn(5, 3, 0, -5, 4, -5, 4, -1, 0, -1)).isEqualTo(empty);
        assertThat(fillOn(5, 3, 0, 4, 4, 4, 4, 9, 0, 9)).isEqualTo(empty);
        // The edge x = y is a right border: the row y has the pixels x < y
        assertThat(fillOn(3, 3, -2, -2, 4, 4, -2, 4)).isEqualTo("...\n#..\n##.\n");
    }

    @Test
    void given_vertexColors_when_smoothFilled_then_eachPixelIsTheirMeanWeightedByNearness()
    {
        // 1. Arrange: red on the left side and blue on the right one
        RGBImageUncompressed image = imageOf(6, 6);
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0, 1, 0, 0);
        polygon.addVertex(4, 0, 0, 0, 1);
        polygon.addVertex(4, 4, 0, 0, 1);
        polygon.addVertex(0, 4, 1, 0, 0);

        // Action
        Rasterizer2D.fillSmoothPolygon(image, polygon);

        // Assert
        for ( int y = 0; y < 6; y++ ) {
            int previousRed = 256;
            for ( int x = 0; x < 6; x++ ) {
                RGBPixel p = image.getPixelRgb(x, y);
                if ( x >= 4 || y >= 4 ) {
                    assertThat(isBlack(p)).as("%d, %d", x, y).isTrue();
                    continue;
                }
                int red = p.getR() & 0xFF;
                int blue = p.getB() & 0xFF;
                assertThat(red).as("%d, %d", x, y).isLessThan(previousRed);
                assertThat(p.getG() & 0xFF).isZero();
                // The weights add one: truncation loses less than a level each
                assertThat(red + blue).as("%d, %d", x, y).isBetween(254, 255);
                previousRed = red;
            }
        }
        // The center is at the same distance of the four vertices
        RGBPixel center = image.getPixelRgb(2, 2);
        assertThat(center.getR() & 0xFF).isEqualTo(127);
        assertThat(center.getB() & 0xFF).isEqualTo(127);
    }

    @Test
    void given_colorsOutOfRange_when_smoothFilled_then_theyAreClampedToTheChannelRange()
    {
        // 1. Arrange
        RGBImageUncompressed image = imageOf(2, 2);
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(0, 0, 3, -1, 1);
        polygon.addVertex(2, 0, 3, -1, 1);
        polygon.addVertex(2, 2, 3, -1, 1);
        polygon.addVertex(0, 2, 3, -1, 1);

        // Action
        Rasterizer2D.fillSmoothPolygon(image, polygon);

        // Assert
        RGBPixel p = image.getPixelRgb(1, 1);
        assertThat(p.getR() & 0xFF).isEqualTo(255);
        assertThat(p.getG() & 0xFF).isZero();
        assertThat(p.getB() & 0xFF).isGreaterThanOrEqualTo(254);
    }

    @Test
    void given_calligraphicLines_when_exported_then_theUnitSquareIsTheWholeImageWithYUp()
    {
        // 1. Arrange
        Calligraphic2DBuffer lines = new Calligraphic2DBuffer();
        lines.add2DLine(new Vector3Dd(-1, -1, 0), new Vector3Dd(1, 1, 0));
        lines.add2DLine(new Vector3Dd(-1, 1, 0), new Vector3Dd(0, 1, 0));
        RGBImageUncompressed image = imageOf(5, 5);

        // Action
        Rasterizer2D.exportRgbImage(lines, image);

        // Assert
        assertThat(textOf(image)).isEqualTo("###.#\n...#.\n..#..\n.#...\n#....\n");
        RGBPixel p = image.getPixelRgb(2, 2);
        assertThat(p.getR() & 0xFF).isEqualTo(255);
        assertThat(p.getG() & 0xFF).isEqualTo(255);
        assertThat(p.getB() & 0xFF).isEqualTo(255);
    }
}
