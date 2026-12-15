package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.EnumSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The regions given by the clipper are compared, by sampling points, with the
point in polygon test of the operands.
*/
class WeilerAthertonPolygonClipperTest
{
    private static final double MARGIN = 2.0e-4;

    enum Kind { CONVEX, STAR, STAR_WITH_HOLE, STAIRS }

    /** Contour around a center, with the radius of each vertex between two limits. */
    private static void addStar(Polygon2D polygon, Random random,
        double cx, double cy, double low, double high, boolean hole)
    {
        // With less vertices the contour could go through its hole
        int n = 8 + random.nextInt(6);
        List<Vertex2D> vertexes = new ArrayList<Vertex2D>();
        for ( int i = 0; i < n; i++ ) {
            double angle = (i + 0.7*random.nextDouble())*2*Math.PI/n;
            double radius = low + (high - low)*random.nextDouble();
            vertexes.add(new Vertex2D(
                cx + radius*Math.cos(angle), cy + radius*Math.sin(angle)));
        }
        if ( hole ) {
            Collections.reverse(vertexes);
        }
        for ( Vertex2D v : vertexes ) {
            polygon.addVertex(v.x, v.y);
        }
    }

    /** Columns with integer coordinates: two of them have many edges in common. */
    private static void addStairs(Polygon2D polygon, Random random)
    {
        int x = random.nextInt(4);
        int y = random.nextInt(3);
        int n = 1 + random.nextInt(4);
        int last = 0;
        polygon.addVertex(x, y);
        polygon.addVertex(x + n, y);
        for ( int i = n - 1; i >= 0; i-- ) {
            int height = 1 + random.nextInt(4);
            if ( height == last ) {
                height++;
            }
            polygon.addVertex(x + i + 1, y + height);
            polygon.addVertex(x + i, y + height);
            last = height;
        }
    }

    private static Polygon2D buildOperand(Kind kind, Random random)
    {
        Polygon2D polygon = new Polygon2D();
        double cx = 2*random.nextDouble();
        double cy = 2*random.nextDouble();
        switch ( kind ) {
          case CONVEX:
            addStar(polygon, random, cx, cy, 1.5, 1.5, false);
            break;
          case STAR:
            addStar(polygon, random, cx, cy, 1, 2, false);
            break;
          case STAR_WITH_HOLE:
            addStar(polygon, random, cx, cy, 1, 2, false);
            polygon.nextLoop();
            addStar(polygon, random, cx, cy, 0.2, 0.6, true);
            break;
          default:
            addStairs(polygon, random);
            break;
        }
        return polygon;
    }

    private static Polygon2D buildRectangle(double x0, double y0, double x1, double y1)
    {
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(x0, y0);
        polygon.addVertex(x1, y0);
        polygon.addVertex(x1, y1);
        polygon.addVertex(x0, y1);
        return polygon;
    }

    private static double areaOf(Polygon2D polygon)
    {
        double area = 0;
        for ( _Polygon2DContour contour : polygon.loops ) {
            int n = contour.vertices.size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.vertices.get(i);
                Vertex2D b = contour.vertices.get((i + 1) % n);
                area += (a.x*b.y - b.x*a.y)/2;
            }
        }
        return area;
    }

    private static boolean contains(Polygon2D polygon, double x, double y)
    {
        boolean inside = false;
        for ( _Polygon2DContour contour : polygon.loops ) {
            int n = contour.vertices.size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.vertices.get(i);
                Vertex2D b = contour.vertices.get((i + 1) % n);
                if ( a.y > y != b.y > y && x < (b.x - a.x)*(y - a.y)/(b.y - a.y) + a.x ) {
                    inside = !inside;
                }
            }
        }
        return inside;
    }

    private static boolean isNearBorder(Polygon2D polygon, double x, double y)
    {
        for ( _Polygon2DContour contour : polygon.loops ) {
            int n = contour.vertices.size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.vertices.get(i);
                Vertex2D b = contour.vertices.get((i + 1) % n);
                double dx = b.x - a.x;
                double dy = b.y - a.y;
                double t = ((x - a.x)*dx + (y - a.y)*dy)/(dx*dx + dy*dy);
                t = Math.max(0, Math.min(1, t));
                if ( Math.hypot(a.x + t*dx - x, a.y + t*dy - y) < MARGIN ) {
                    return true;
                }
            }
        }
        return false;
    }

    @ParameterizedTest
    @EnumSource(Kind.class)
    void given_randomPolygons_when_clippedAndJoined_then_theRegionsAreRight(Kind kind)
    {
        Random random = new Random(17);
        for ( int k = 0; k < 400; k++ ) {
            // 1. Arrange
            Polygon2D a = buildOperand(kind, random);
            Polygon2D b = buildOperand(kind, random);
            Polygon2D inner = new Polygon2D();
            Polygon2D outer = new Polygon2D();
            Polygon2D union = new Polygon2D();
            WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

            // Action
            clipper.clipPolygons(b, a, inner, outer);
            boolean abandoned = clipper.isLastClipAbandoned();
            clipper.unionPolygons(a, b, union);

            // Assert
            assertThat(abandoned).isFalse();
            int errors = 0;
            for ( int i = 0; i < 30*30; i++ ) {
                double x = -2.03 + (i % 30)*0.34;
                double y = -2.04 + (i/30)*0.34;
                if ( isNearBorder(a, x, y) || isNearBorder(b, x, y) ) {
                    continue;
                }
                boolean inA = contains(a, x, y);
                boolean inB = contains(b, x, y);
                if ( contains(inner, x, y) != (inA && inB) ||
                     contains(outer, x, y) != (inA && !inB) ||
                     contains(union, x, y) != (inA || inB) ) {
                    errors++;
                }
            }
            assertThat(errors).as("wrong samples of the pair %d", k).isZero();
        }
    }

    @ParameterizedTest
    @CsvSource({
        // Subject, clip, and area of the intersection
        "0, 0, 4, 4,  1, 1, 2, 2,  1",
        "1, 1, 2, 2,  0, 0, 4, 4,  1",
        "0, 0, 1, 1,  2, 2, 3, 3,  0",
        "0, 0, 1, 1,  0, 0, 1, 1,  1",
        // With edges in common: one, two or three, and from outside
        "0, 1, 1, 2,  0, 0, 4, 4,  1",
        "0, 0, 1, 1,  0, 0, 4, 4,  1",
        "0, 0, 1, 4,  0, 0, 4, 4,  4",
        "0, 0, 4, 4,  0, 0, 1, 4,  4",
        "0, 0, 1, 1,  1, 0, 2, 1,  0",
        "0, 0, 1, 1,  1, 1, 2, 2,  0"
    })
    void given_twoRectangles_when_clippedAndJoined_then_theAreasAreRight(
        double sx0, double sy0, double sx1, double sy1,
        double cx0, double cy0, double cx1, double cy1, double expected)
    {
        // 1. Arrange
        Polygon2D subject = buildRectangle(sx0, sy0, sx1, sy1);
        Polygon2D clip = buildRectangle(cx0, cy0, cx1, cy1);
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();
        Polygon2D union = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.clipPolygons(clip, subject, inner, outer);
        clipper.unionPolygons(subject, clip, union);

        // Assert
        double subjectArea = areaOf(subject);
        assertThat(areaOf(inner)).isCloseTo(expected, within(1e-9));
        assertThat(areaOf(outer)).isCloseTo(subjectArea - expected, within(1e-9));
        assertThat(areaOf(union)).isCloseTo(subjectArea + areaOf(clip) - expected, within(1e-9));
    }

    /** The vertices used to be removed, as the angles between the edges are small. */
    @ParameterizedTest
    @ValueSource(ints = {12, 500, 720})
    void given_aCircle_when_clippedByItsDiameter_then_theAreasAreTheHalf(int sides)
    {
        // 1. Arrange
        Polygon2D circle = new Polygon2D();
        for ( int i = 0; i < sides; i++ ) {
            double angle = (i + 0.5)*2*Math.PI/sides;
            circle.addVertex(Math.cos(angle), Math.sin(angle));
        }
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(
            buildRectangle(0, -2, 2, 2), circle, inner, outer);

        // Assert
        assertThat(areaOf(inner)).isCloseTo(areaOf(circle)/2, within(1e-6));
        assertThat(areaOf(outer)).isCloseTo(areaOf(circle)/2, within(1e-6));
    }

    @Test
    void given_repeatedAndCollinearVertices_when_clipped_then_theyAreRemoved()
    {
        // 1. Arrange
        Polygon2D subject = new Polygon2D();
        double[][] points = {
            {1, 0}, {2, 0}, {2, 0}, {2, 1}, {2, 2}, {0, 2}, {0, 1}, {0, 0}, {0, 0}
        };
        for ( double[] p : points ) {
            subject.addVertex(p[0], p[1]);
        }
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(
            buildRectangle(-1, -1, 3, 3), subject, inner, outer);

        // Assert
        assertThat(inner.loops).hasSize(1);
        assertThat(inner.loops.get(0).vertices).hasSize(4);
        assertThat(areaOf(inner)).isEqualTo(4);
        assertThat(areaOf(outer)).isZero();
    }

    private static Polygon2D buildPolygon(double... coordinates)
    {
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < coordinates.length; i += 2 ) {
            polygon.addVertex(coordinates[i], coordinates[i + 1]);
        }
        return polygon;
    }

    /** The vertex (5, 0.4995) is under the edge, at less than the tolerance. */
    @Test
    void given_contourTouchingAnEdgeWithAVertex_when_clipped_then_itIsOutside()
    {
        // 1. Arrange
        Polygon2D subject = buildPolygon(0, 0, 10, 0, 10, 1);
        Polygon2D clip = buildPolygon(5, 0.4995, 6, 3, 4, 3);
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(clip, subject, inner, outer);

        // Assert
        assertThat(areaOf(inner)).isZero();
        assertThat(areaOf(outer)).isCloseTo(5, within(1e-9));
    }

    /** The edge to (5, 0.0003) crosses the one of the square with an angle of 0.4 degrees. */
    @Test
    void given_contourCrossingAtAVertexWithASmallAngle_when_clipped_then_theCutIsFound()
    {
        // 1. Arrange
        Polygon2D subject = buildRectangle(0, 0, 10, 10);
        Polygon2D clip = buildPolygon(0.5, -0.03, 5, 0.0003, 9, 5, 2, 8);
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();

        // Action
        new WeilerAthertonPolygonClipper().clipPolygons(clip, subject, inner, outer);

        // Assert
        assertThat(areaOf(inner)).isCloseTo(areaOf(clip), within(0.1));
        assertThat(areaOf(inner) + areaOf(outer)).isCloseTo(100, within(0.01));
    }

    @Test
    void given_nestedContours_when_clipped_then_theHolesAreClassified()
    {
        // 1. Arrange
        Polygon2D subject = buildRectangle(0, 0, 4, 4);
        subject.nextLoop();
        subject.addVertex(1, 1);
        subject.addVertex(1, 3);
        subject.addVertex(3, 3);
        subject.addVertex(3, 1);
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.clipPolygons(buildRectangle(5, 5, 6, 6), subject, new Polygon2D(), new Polygon2D());

        // Assert
        assertThat(clipper.getSubjectPolyWA().loops).extracting(loop -> loop.isHole)
            .containsExactly(false, true);
        assertThat(clipper.getClipPolyWA().loops).extracting(loop -> loop.isHole)
            .containsExactly(false);
    }

    @Test
    void given_noOutputPolygon_when_clipped_then_nothingIsDone()
    {
        // 1. Arrange
        Polygon2D a = buildRectangle(0, 0, 2, 2);
        Polygon2D b = buildRectangle(1, 1, 3, 3);
        Polygon2D out = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.clipPolygons(b, a, null, out);
        clipper.clipPolygons(b, a, out, null);
        clipper.unionPolygons(a, b, null);
        clipper.unionPolygons(null, b, out);
        clipper.unionPolygons(a, null, out);

        // Assert
        assertThat(areaOf(out)).isZero();
        assertThat(clipper.getClipPolyWA()).isNull();
    }
}
