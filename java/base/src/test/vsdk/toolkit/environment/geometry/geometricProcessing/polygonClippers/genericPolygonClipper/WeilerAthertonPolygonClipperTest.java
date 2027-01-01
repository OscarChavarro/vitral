package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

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
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
The regions given by the clipper are compared, by sampling points, with the
point in polygon test of the operands.
*/
class WeilerAthertonPolygonClipperTest
{
    private static final double MARGIN = 2.0e-4;

    enum Kind { CONVEX, STAR, STAR_WITH_HOLE, STAIRS }

    private static void addRectangle(Polygon2D polygon, double x0, double y0, double x1, double y1)
    {
        polygon.addVertex(x0, y0);
        polygon.addVertex(x1, y0);
        polygon.addVertex(x1, y1);
        polygon.addVertex(x0, y1);
    }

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
            polygon.addVertex(v.getX(), v.getY());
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
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            int n = contour.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.getVertices().get(i);
                Vertex2D b = contour.getVertices().get((i + 1) % n);
                area += (a.getX()*b.getY() - b.getX()*a.getY())/2;
            }
        }
        return area;
    }

    private static boolean contains(Polygon2D polygon, double x, double y)
    {
        boolean inside = false;
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            int n = contour.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.getVertices().get(i);
                Vertex2D b = contour.getVertices().get((i + 1) % n);
                if ( a.getY() > y != b.getY() > y && x < (b.getX() - a.getX())*(y - a.getY())/(b.getY() - a.getY()) + a.getX() ) {
                    inside = !inside;
                }
            }
        }
        return inside;
    }

    private static boolean isNearBorder(Polygon2D polygon, double x, double y)
    {
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            int n = contour.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = contour.getVertices().get(i);
                Vertex2D b = contour.getVertices().get((i + 1) % n);
                double dx = b.getX() - a.getX();
                double dy = b.getY() - a.getY();
                double t = ((x - a.getX())*dx + (y - a.getY())*dy)/(dx*dx + dy*dy);
                t = Math.max(0, Math.min(1, t));
                if ( Math.hypot(a.getX() + t*dx - x, a.getY() + t*dy - y) < MARGIN ) {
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

    /** The vertices are kept, although the angles between the edges are small. */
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

    /**
    The repeated vertices are one node; the collinear ones are vertices of the
    operand, and the clipped contours keep them.
    */
    @Test
    void given_repeatedAndCollinearVertices_when_clipped_then_theRepeatedOnesAreRemoved()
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
        assertThat(inner.getLoops()).hasSize(1);
        assertThat(inner.getLoops().get(0).getVertices()).hasSize(7);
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
        assertThat(clipper.getSubjectPolyWA().getLoops()).extracting(loop -> loop.isHole())
            .containsExactly(false, true);
        assertThat(clipper.getClipPolyWA().getLoops()).extracting(loop -> loop.isHole())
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

    /** Linear congruential generator, the same one of the C++ tests. */
    private static final class TestRandom
    {
        private long state;

        TestRandom(long seed)
        {
            state = seed;
        }

        double next()
        {
            state = (state*1103515245L + 12345L) & 0x7fffffffL;
            return (double)(state >> 8)/(double)(0x7fffffffL >> 8);
        }

        int next(int limit)
        {
            int value = (int)(next()*limit);
            return value < limit ? value : limit - 1;
        }
    }

    // Helpers of the tests of degenerate operands: a margin relative to the size
    // of the operands, and the crossings between the edges of a result

    private static double diagonalOf(Polygon2D a, Polygon2D b)
    {
        double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
        Polygon2D[] polygons = {a, b};
        for ( int p = 0; p < 2; p++ ) {
            for ( _Polygon2DContour contour : polygons[p].getLoops() ) {
                for ( Vertex2D v : contour.getVertices() ) {
                    minX = v.getX() < minX ? v.getX() : minX;
                    maxX = v.getX() > maxX ? v.getX() : maxX;
                    minY = v.getY() < minY ? v.getY() : minY;
                    maxY = v.getY() > maxY ? v.getY() : maxY;
                }
            }
        }
        return Math.sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
    }

    private static double distanceToBorder(Polygon2D polygon, double x, double y)
    {
        double best = 1e300;
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            int n = contour.getVertices().size();
            for ( int j = 0; j < n; j++ ) {
                Vertex2D a = contour.getVertices().get(j);
                Vertex2D b = contour.getVertices().get((j + 1) % n);
                double dx = b.getX() - a.getX();
                double dy = b.getY() - a.getY();
                double length2 = dx*dx + dy*dy;
                double t = length2 > 0 ? ((x - a.getX())*dx + (y - a.getY())*dy)/length2 : 0;
                t = t < 0 ? 0 : t > 1 ? 1 : t;
                double ex = a.getX() + t*dx - x;
                double ey = a.getY() + t*dy - y;
                double d = Math.sqrt(ex*ex + ey*ey);
                best = d < best ? d : best;
            }
        }
        return best;
    }

    private static double sideOf(Vertex2D a, Vertex2D b, Vertex2D c)
    {
        return (b.getX() - a.getX())*(c.getY() - a.getY()) - (b.getY() - a.getY())*(c.getX() - a.getX());
    }

    /** Edges that cross at a point inside both; collinear ones do not count. */
    private static int countCrossings(Polygon2D polygon)
    {
        List<Vertex2D> starts = new ArrayList<Vertex2D>();
        List<Vertex2D> ends = new ArrayList<Vertex2D>();
        for ( _Polygon2DContour contour : polygon.getLoops() ) {
            int n = contour.getVertices().size();
            for ( int j = 0; j < n; j++ ) {
                starts.add(contour.getVertices().get(j));
                ends.add(contour.getVertices().get((j + 1) % n));
            }
        }
        int crossings = 0;
        for ( int i = 0; i < starts.size(); i++ ) {
            for ( int j = i + 1; j < starts.size(); j++ ) {
                Vertex2D a = starts.get(i);
                Vertex2D b = ends.get(i);
                Vertex2D c = starts.get(j);
                Vertex2D d = ends.get(j);
                double tolerance = 1.0e-12*Math.sqrt((b.getX() - a.getX())*(b.getX() - a.getX()) + (b.getY() - a.getY())*(b.getY() - a.getY()))*
                    Math.sqrt((d.getX() - c.getX())*(d.getX() - c.getX()) + (d.getY() - c.getY())*(d.getY() - c.getY()));
                double s1 = sideOf(c, d, a);
                double s2 = sideOf(c, d, b);
                double s3 = sideOf(a, b, c);
                double s4 = sideOf(a, b, d);
                if ( Math.abs(s1) <= tolerance || Math.abs(s2) <= tolerance ||
                     Math.abs(s3) <= tolerance || Math.abs(s4) <= tolerance ) {
                    continue;
                }
                if ( (s1 < 0) != (s2 < 0) && (s3 < 0) != (s4 < 0) ) {
                    crossings++;
                }
            }
        }
        return crossings;
    }

    /**
    Clips and joins two operands, and compares the results with the operands at
    points of a grid over them, away from their borders (at three times the
    contact distance of the clipper). Also checks that no traversal was
    abandoned and that the edges of the results do not cross.
    @return the number of points with a wrong result
    */
    private static int checkOperations(Polygon2D clip, Polygon2D subject, int samples, String name)
    {
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();
        Polygon2D both = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();
        clipper.clipPolygons(clip, subject, inner, outer);
        assertThat(clipper.isLastClipAbandoned()).as("clip abandoned in %s", name).isFalse();
        clipper.unionPolygons(clip, subject, both);
        assertThat(clipper.isLastClipAbandoned()).as("union abandoned in %s", name).isFalse();
        assertThat(countCrossings(inner)).as("crossings of the inner part in %s", name).isZero();
        assertThat(countCrossings(outer)).as("crossings of the outer part in %s", name).isZero();
        assertThat(countCrossings(both)).as("crossings of the union in %s", name).isZero();

        double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
        Polygon2D[] polygons = {clip, subject};
        for ( int p = 0; p < 2; p++ ) {
            for ( _Polygon2DContour contour : polygons[p].getLoops() ) {
                for ( Vertex2D v : contour.getVertices() ) {
                    minX = v.getX() < minX ? v.getX() : minX;
                    maxX = v.getX() > maxX ? v.getX() : maxX;
                    minY = v.getY() < minY ? v.getY() : minY;
                    maxY = v.getY() > maxY ? v.getY() : maxY;
                }
            }
        }
        double margin = 3.0e-4*diagonalOf(clip, subject);
        int errors = 0;
        for ( int i = 0; i < samples*samples; i++ ) {
            double x = minX + (maxX - minX)*((i % samples) + 0.37)/samples;
            double y = minY + (maxY - minY)*((i/samples) + 0.41)/samples;
            if ( distanceToBorder(clip, x, y) < margin || distanceToBorder(subject, x, y) < margin ) {
                continue;
            }
            boolean inClip = contains(clip, x, y);
            boolean inSubject = contains(subject, x, y);
            if ( contains(inner, x, y) != (inClip && inSubject) ||
                 contains(outer, x, y) != (inSubject && !inClip) ||
                 contains(both, x, y) != (inClip || inSubject) ) {
                errors++;
            }
        }
        return errors;
    }

    private static void addContours(Polygon2D polygon, double[] values)
    {
        // Number of contours, then for each one its number of vertices and them
        int contours = (int)values[0];
        int k = 1;
        for ( int c = 0; c < contours; c++ ) {
            if ( c > 0 ) {
                polygon.nextLoop();
            }
            int n = (int)values[k++];
            for ( int i = 0; i < n; i++, k += 2 ) {
                polygon.addVertex(values[k], values[k + 1]);
            }
        }
    }

    /**
    Operands of discontinuity meshing in RenderPark (scene 02, corridor) that
    the previous traversal abandoned: shadow pieces clipped to the same thin
    receiver, with collinear edges over each other and vertices at 1e-10.
    */
    @Test
    void givesTheRegionsOfShadowPiecesOverAReceiver()
    {
        // A union: a contour of the first operand and the second one are almost
        // the same thin quadrilateral
        double[] union1A = {2,
            4, 13.23529411764706, 6.6176470588235299, 19.565217391304351, 0,
               20, -8.0401842229833529e-17, 20, 10,
            4, 11.274999999999999, 5.6375000000000002, 15.462857142857143, 0,
               16.60481045691995, 0, 11.850701008533974, 5.9253505042669872};
        double[] union1B = {1,
            4, 11.849303907179213, 5.9246519535896063, 16.601979240245075, 0,
               16.606205029733246, 0, 11.851389124902715, 5.9256945624513566};
        // A penumbra: two pieces that share a vertex, clipped by the receiver
        double[] penumbraClip = {2,
            5, 5.0997893132930967, 0.026171632396127898, 5.0621900819361976, 0.026171632396128075,
               5.0516543854003322, 0.0056749455833029153, 5.0275790533050895, 0,
               5.086767760052207, 0,
            5, 4.9111456795362756, -2.3283064365386963e-10, 5.0275790533050895, 0,
               5.0409751804716398, 0.026171632396128075, 4.9670771575390766, 0.026171632396128075,
               4.9148238300230469, 0.0076580450345596828};
        double[] penumbraSubject = {1,
            4, 5.4063120032422374, 0, 5.4207213055786676, 0.026171632396127898,
               4.5627573418771092, 0.026171632396127898, 4.5511124186450616, 0};
        // A union with an operand whose contours touch themselves
        double[] union2A = {2,
            10, 4.901870291472294, 0, 4.8912032572703446, 0.023248075305974666,
                4.9020162654764583, 8.8817841970012523e-16, 5.0359059195921985, 0,
                5.0344799226633699, 0.0030291741003480128, 5.0360926106325401, 8.8817841970012523e-16,
                5.3280472185684209, 0, 5.3148121591368414, 0.026171632387076739,
                4.8002613793853168, 0.026171632387076649, 4.8122102534063664, 0,
            9, 4.507670302356221, 0.026171632387076649, 4.5102685401482692, 0.01985899723513276,
               4.7917836216883973, 3.0814879110195774e-33, 4.8121419033451893, 0,
               4.8002613793853168, 0.026171632387076649, 4.5110052024449292, 0.026171632387076649,
               4.5126102193714139, 0.022275005745202872, 4.7917836216883973, 0,
               4.7798856793327307, 0.026171632387076739};
        double[] union2B = {1,
            4, 4.50629110040627, 0.026171632387076649, 4.5099382592829285, 0.017307831959653273,
               4.7890963851751174, 0, 4.7772051431620621, 0.026171632387076739};
        // A union where a vertex of the second operand, moved onto an edge of the
        // first one, would be next to the end of that edge
        double[] union3A = {2,
            3, 13.492063492063492, 6.746031746031746, 20, 0.68181818181818343, 20, 10,
            4, 17.425152250914834, 0, 12.05270701943032, 6.0263535097151593,
               11.311252087548819, 5.6556260437744097, 15.869906097789734, 0};
        double[] union3B = {1,
            4, 11.310486944371176, 5.6552434721855889, 15.868348642683014, 1.7763568394002505e-15,
               15.872467031818815, 0, 11.312510116230175, 5.6562550581150877};
        double[][][] cases = {{union1A, union1B}, {penumbraClip, penumbraSubject}, {union2A, union2B},
                              {union3A, union3B}};
        for ( int i = 0; i < 4; i++ ) {
            Polygon2D clip = new Polygon2D();
            Polygon2D subject = new Polygon2D();
            addContours(clip, cases[i][0]);
            addContours(subject, cases[i][1]);
            assertThat(checkOperations(clip, subject, 200, "case " + i)).as("case %d", i).isZero();
        }
    }

    /**
    Vertices of a grid, with noise from none to the contact distance of the
    clipper: collinear edges over each other, shared vertices, contours that
    cross themselves and each other, at three scales.
    */
    private static void addGridOperand(Polygon2D polygon, TestRandom random, int kind, double scale, double noise)
    {
        int contours = kind == 1 ? 1 + random.next(3) : 1;
        for ( int c = 0; c < contours; c++ ) {
            if ( c > 0 ) {
                polygon.nextLoop();
            }
            if ( kind == 2 ) {
                double x0 = random.next(4);
                double y0 = random.next(4);
                double x1 = x0 + 1 + random.next(3);
                double y1 = y0 + 1 + random.next(3);
                double nx = noise*(random.next() - 0.5);
                double ny = noise*(random.next() - 0.5);
                polygon.addVertex(scale*(x0 + nx), scale*(y0 + ny));
                polygon.addVertex(scale*(x1 + nx), scale*y0);
                polygon.addVertex(scale*x1, scale*(y1 + ny));
                polygon.addVertex(scale*x0, scale*y1);
                continue;
            }
            int n = 3 + random.next(6);
            for ( int i = 0; i < n; i++ ) {
                double x = random.next(5) + noise*(random.next() - 0.5);
                double y = random.next(5) + noise*(random.next() - 0.5);
                polygon.addVertex(scale*x, scale*y);
            }
        }
    }

    @Test
    void givesTheRegionsOfDegeneratePolygons()
    {
        double[] scales = {1.0e-6, 1.0, 1.0e6};
        double[] noises = {0, 1.0e-12, 1.0e-6, 5.0e-5, 3.0e-4};
        TestRandom random = new TestRandom(41);
        for ( int k = 0; k < 900; k++ ) {
            Polygon2D clip = new Polygon2D();
            Polygon2D subject = new Polygon2D();
            double scale = scales[k % 3];
            double noise = noises[(k/3) % 5];
            addGridOperand(clip, random, (k/15) % 3, scale, noise);
            addGridOperand(subject, random, (k/45) % 3, scale, noise);
            assertThat(checkOperations(clip, subject, 40, "case " + k)).as("case %d", k).isZero();
        }
    }

    /**
    As discontinuity meshing: trapezoids over a thin strip, some with vertices
    off its sides by 1e-10, joined one by one.
    */
    @Test
    void joinsPiecesOverAThinStrip()
    {
        TestRandom random = new TestRandom(7);
        double width = 20;
        double height = 0.026;
        List<Polygon2D> pieces = new ArrayList<Polygon2D>();
        Polygon2D accumulated = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();
        for ( int p = 0; p < 30; p++ ) {
            double xa = width*random.next(40)/40.0;
            double xb = xa + width*(1 + random.next(6))/40.0;
            double shift = width*(random.next(3) - 1)/80.0;
            Polygon2D piece = new Polygon2D();
            double low = p % 2 == 0 ? 0 : -2.3e-10;
            piece.addVertex(xa, low);
            piece.addVertex(xb, 0);
            piece.addVertex(xb + shift, height);
            piece.addVertex(xa + shift, p % 3 == 0 ? height*(1 - 1.0e-12) : height);
            pieces.add(piece);
            Polygon2D joined = new Polygon2D();
            clipper.unionPolygons(accumulated, piece, joined);
            assertThat(clipper.isLastClipAbandoned()).as("piece %d", p).isFalse();
            assertThat(countCrossings(joined)).as("piece %d", p).isZero();
            accumulated.getLoops().clear();
            for ( _Polygon2DContour contour : joined.getLoops() ) {
                accumulated.nextLoop();
                for ( Vertex2D v : contour.getVertices() ) {
                    accumulated.addVertex(v.getX(), v.getY());
                }
            }
        }
        int errors = 0;
        for ( int i = 0; i < 2000; i++ ) {
            for ( int j = 0; j < 7; j++ ) {
                double x = -1 + 23*(i + 0.37)/2000;
                double y = height*(j + 0.5)/7;
                boolean near = false;
                boolean covered = false;
                for ( Polygon2D piece : pieces ) {
                    near = near || distanceToBorder(piece, x, y) < 3.0e-4*width;
                    covered = covered || contains(piece, x, y);
                }
                if ( !near && contains(accumulated, x, y) != covered ) {
                    errors++;
                }
            }
        }
        assertThat(errors).isZero();
    }

    /** The traversal has no limit of vertices. */
    @Test
    void clipsContoursOfMoreThanFiveThousandVertices()
    {
        // 1. Arrange
        int n = 20000;
        Polygon2D first = new Polygon2D();
        Polygon2D second = new Polygon2D();
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();
        Polygon2D both = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();
        for ( int i = 0; i < n; i++ ) {
            first.addVertex(Math.cos((i + 0.5)*2*Math.PI/n), Math.sin((i + 0.5)*2*Math.PI/n));
            second.addVertex(1 + Math.cos((i + 0.25)*2*Math.PI/n), Math.sin((i + 0.25)*2*Math.PI/n));
        }
        Polygon2D half = buildRectangle(0, -2, 2, 2);

        // Action and assert
        clipper.clipPolygons(half, first, inner, outer);
        assertThat(clipper.isLastClipAbandoned()).isFalse();
        assertThat(areaOf(inner)).isCloseTo(Math.PI/2, within(1.0e-6));
        assertThat(areaOf(outer)).isCloseTo(Math.PI/2, within(1.0e-6));
        // Two circles of radius 1 at a distance 1: lens of 2 pi/3 - sqrt(3)/2
        double lens = 2*Math.PI/3 - Math.sqrt(3.0)/2;
        clipper.clipPolygons(second, first, inner, outer);
        assertThat(clipper.isLastClipAbandoned()).isFalse();
        assertThat(areaOf(inner)).isCloseTo(lens, within(1.0e-6));
        assertThat(areaOf(outer)).isCloseTo(Math.PI - lens, within(1.0e-6));
        clipper.unionPolygons(first, second, both);
        assertThat(clipper.isLastClipAbandoned()).isFalse();
        assertThat(areaOf(both)).isCloseTo(2*Math.PI - lens, within(1.0e-6));
    }

    /** The contours of the result do not cross where they touch. */
    @Test
    void separatesContoursTouchingAtAVertex()
    {
        // 1. Arrange
        Polygon2D a = buildRectangle(0, 0, 1, 1);
        Polygon2D b = buildRectangle(1, 1, 2, 2);
        Polygon2D both = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.unionPolygons(a, b, both);

        // Assert
        assertThat(both.getLoops()).hasSize(2);
        assertThat(both.getLoops().get(0).getVertices()).hasSize(4);
        assertThat(both.getLoops().get(1).getVertices()).hasSize(4);
        assertThat(areaOf(both)).isCloseTo(2.0, within(1.0e-12));
    }

    /** A point is inside an operand when it is inside an odd number of contours. */
    @Test
    void clipsAContourThatCrossesItself()
    {
        // 1. Arrange: a bow tie, clipped by its left half
        Polygon2D bowTie = buildPolygon(0, 0, 2, 2, 2, 0, 0, 2);
        Polygon2D left = buildRectangle(-1, -1, 1, 3);
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();
        WeilerAthertonPolygonClipper clipper = new WeilerAthertonPolygonClipper();

        // Action
        clipper.clipPolygons(left, bowTie, inner, outer);

        // Assert: each half is a triangle, counterclockwise
        assertThat(clipper.isLastClipAbandoned()).isFalse();
        assertThat(areaOf(inner)).isCloseTo(1.0, within(1.0e-12));
        assertThat(areaOf(outer)).isCloseTo(1.0, within(1.0e-12));
        assertThat(contains(inner, 0.3, 1.0)).isTrue();
        assertThat(contains(outer, 1.7, 1.0)).isTrue();
        assertThat(contains(inner, 1.0, 0.3)).isFalse();
    }

    @Test
    void given_aStripNarrowerThanTheDefaultTolerance_when_clipped_then_onlyASmallContactFractionKeepsIt()
    {
        // Arrange: a strip of 0.00005 over a square of side 1
        Polygon2D square = new Polygon2D();
        Polygon2D strip = new Polygon2D();
        Polygon2D innerByDefault = new Polygon2D();
        Polygon2D outerByDefault = new Polygon2D();
        Polygon2D inner = new Polygon2D();
        Polygon2D outer = new Polygon2D();
        addRectangle(square, 0, 0, 1, 1);
        addRectangle(strip, 0.5, 0.25, 0.50005, 0.75);
        WeilerAthertonPolygonClipper defaultClipper = new WeilerAthertonPolygonClipper();
        WeilerAthertonPolygonClipper fineClipper = new WeilerAthertonPolygonClipper(1.0e-7);

        // Action
        defaultClipper.clipPolygons(strip, square, innerByDefault, outerByDefault);
        fineClipper.clipPolygons(strip, square, inner, outer);

        // Assert
        assertThat(areaOf(innerByDefault)).isCloseTo(0.0, within(1.0e-12));
        assertThat(areaOf(outerByDefault)).isCloseTo(1.0, within(1.0e-12));
        assertThat(areaOf(inner)).isCloseTo(0.000025, within(1.0e-12));
        assertThat(areaOf(outer)).isCloseTo(0.999975, within(1.0e-12));
    }

    @ParameterizedTest
    @ValueSource(doubles = {0.0, 1.0e-10, 1.0, Double.NaN})
    void given_aContactFractionOutOfRange_when_constructed_then_isRejected(double contactFraction)
    {
        assertThatThrownBy(() -> new WeilerAthertonPolygonClipper(contactFraction))
            .isInstanceOf(IllegalArgumentException.class);
    }
}
