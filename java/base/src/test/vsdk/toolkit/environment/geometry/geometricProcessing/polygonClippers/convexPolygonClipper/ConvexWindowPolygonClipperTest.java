package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.convexPolygonClipper;

import java.util.Arrays;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

class ConvexWindowPolygonClipperTest
{
    /** The window [-1, 1] x [-1, 1], in homogeneous coordinates. */
    private static final HomogeneousHalfSpace[] WINDOW = {
        new HomogeneousHalfSpace(-1, 0, 0, -1), new HomogeneousHalfSpace(1, 0, 0, -1),
        new HomogeneousHalfSpace(0, -1, 0, -1), new HomogeneousHalfSpace(0, 1, 0, -1)
    };
    private static final long MASK =
        ScreenPolygon.attributeBit(PolygonVertex.SX) | ScreenPolygon.attributeBit(PolygonVertex.SY) |
        ScreenPolygon.attributeBit(PolygonVertex.SW) | ScreenPolygon.attributeBit(PolygonVertex.U);

    /** Regular polygon; the attribute u is a linear function, and v is not in the mask. */
    private static ScreenPolygon buildPolygon(int n, double cx, double cy, double radius, double phase)
    {
        PolygonVertex[] v = new PolygonVertex[n];
        for ( int i = 0; i < n; i++ ) {
            double angle = phase + 2*Math.PI*i/n;
            double x = cx + radius*Math.cos(angle);
            double y = cy + radius*Math.sin(angle);
            v[i] = new PolygonVertex(x, y, 0, 1, 0, 0, 0, 3*x - 2*y + 1, 7, 0, 0, 0);
        }
        return new ScreenPolygon(n, MASK, v);
    }

    private static double areaOf(ScreenPolygon p)
    {
        double area = 0;
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            PolygonVertex a = p.getVertex(i);
            PolygonVertex b = p.getVertex((i + 1) % p.getNumberOfVertices());
            area += (a.getSx()*b.getSy() - b.getSx()*a.getSy())/2;
        }
        return area;
    }

    @ParameterizedTest
    @ValueSource(ints = {3, 4, 5, 6})
    void given_randomPolygons_when_clippedByAPlaneAndItsOpposite_then_thePartsCompleteThem(int n)
    {
        Random random = new Random(n);
        for ( int k = 0; k < 300; k++ ) {
            // 1. Arrange
            ScreenPolygon polygon = buildPolygon(n, random.nextDouble() - 0.5,
                random.nextDouble() - 0.5, 1, random.nextDouble());
            double a = random.nextDouble() - 0.5;
            double b = random.nextDouble() - 0.5;
            double d = 0.6*random.nextDouble() - 0.3;

            // Action
            ScreenPolygon in = ConvexWindowPolygonClipper.clipToHalfSpace(
                polygon, new HomogeneousHalfSpace(a, b, 0, d));
            ScreenPolygon out = ConvexWindowPolygonClipper.clipToHalfSpace(
                polygon, new HomogeneousHalfSpace(-a, -b, 0, -d));

            // Assert
            assertThat(areaOf(in) + areaOf(out)).isCloseTo(areaOf(polygon), within(1e-9));
            assertThat(in.getMask()).isEqualTo(MASK);
            for ( int i = 0; i < in.getNumberOfVertices(); i++ ) {
                PolygonVertex v = in.getVertex(i);
                assertThat(a*v.getSx() + b*v.getSy() + d).isLessThan(1e-12);
                assertThat(v.getU()).isCloseTo(3*v.getSx() - 2*v.getSy() + 1, within(1e-9));
                assertThat(v.getV()).isIn(0.0, 7.0);
            }
        }
    }

    @Test
    void given_aPolygonAroundTheWindow_when_clipped_then_theWindowIsLeft()
    {
        // 1. Arrange
        ScreenPolygon polygon = buildPolygon(6, 0, 0, 5, 0.1);

        // Action
        ScreenPolygon clipped = ConvexWindowPolygonClipper.clipToHalfSpaces(polygon, WINDOW, 4);

        // Assert
        assertThat(clipped.getNumberOfVertices()).isEqualTo(4);
        assertThat(areaOf(clipped)).isCloseTo(4, within(1e-9));
    }

    @Test
    void given_aPolygonInsideOrOutside_when_clipped_then_itIsTheSameOrEmpty()
    {
        // 1. Arrange
        ScreenPolygon inside = buildPolygon(5, 0.1, 0.1, 0.5, 0);
        ScreenPolygon outside = buildPolygon(5, 3, 3, 0.5, 0);

        // Action
        ScreenPolygon same = ConvexWindowPolygonClipper.clipToHalfSpaces(inside, WINDOW, 4);
        ScreenPolygon empty = ConvexWindowPolygonClipper.clipToHalfSpaces(outside, WINDOW, 4);

        // Assert
        assertThat(same.getNumberOfVertices()).isEqualTo(5);
        for ( int i = 0; i < 5; i++ ) {
            assertThat(same.getVertex(i)).isSameAs(inside.getVertex(i));
        }
        assertThat(empty.getNumberOfVertices()).isZero();
        assertThat(empty.getMask()).isEqualTo(MASK);
    }

    /** A segment from the front to the back of the observer, where sw is negative. */
    @Test
    void given_aVertexBehindTheObserver_when_clippedByTheNearPlane_then_itIsCutInHomogeneousSpace()
    {
        // 1. Arrange
        long mask = MASK | ScreenPolygon.attributeBit(PolygonVertex.SZ);
        ScreenPolygon triangle = new ScreenPolygon(3, mask, new PolygonVertex[] {
            new PolygonVertex(0, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
            new PolygonVertex(1, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
            new PolygonVertex(0, 2, -1, -1, 0, 0, 0, 4, 0, 0, 0, 0)});

        // Action
        ScreenPolygon clipped = ConvexWindowPolygonClipper.clipToHalfSpace(
            triangle, new HomogeneousHalfSpace(0, 0, 0, -1));

        // Assert
        assertThat(clipped.getNumberOfVertices()).isEqualTo(4);
        for ( int i = 0; i < 4; i++ ) {
            assertThat(clipped.getVertex(i).getSw()).isGreaterThanOrEqualTo(0);
            assertThat(clipped.getVertex(i).getSz()).isEqualTo(clipped.getVertex(i).getSw());
        }
        assertThat(clipped.getVertex(0).getU()).isCloseTo(3, within(1e-12));
        assertThat(clipped.getVertex(0).getSy()).isCloseTo(1.5, within(1e-12));
    }

    @Test
    void given_theMaximumOfVertices_when_aPlaneAddsOne_then_itIsAFatalError()
    {
        // 1. Arrange
        ScreenPolygon full = buildPolygon(ScreenPolygon.MAXIMUM_SIDES_PER_POLYGON, 0, 0, 1, 0.1);

        // Action and Assert
        assertThatThrownBy(() -> ConvexWindowPolygonClipper.clipToHalfSpace(
            full, new HomogeneousHalfSpace(1, 0, 0, -0.99)))
            .isInstanceOf(VSDKFatalException.class).hasMessageContaining("too many vertices");
    }

    @Test
    void given_aWrongNumberOfVertices_when_thePolygonIsBuilt_then_itIsAFatalError()
    {
        // 1. Arrange
        int tooMany = ScreenPolygon.MAXIMUM_SIDES_PER_POLYGON + 1;

        // Action and Assert
        assertThatThrownBy(() -> new ScreenPolygon(tooMany, 0, new PolygonVertex[tooMany]))
            .isInstanceOf(VSDKFatalException.class);
        assertThatThrownBy(() -> new ScreenPolygon(-1, 0, new PolygonVertex[0]))
            .isInstanceOf(VSDKFatalException.class);
    }

    @Test
    void given_attributesInOrder_when_read_then_eachOneHasItsIndex()
    {
        // 1. Arrange
        double[] values = new double[PolygonVertex.NUMBER_OF_ATTRIBUTES];
        Arrays.setAll(values, i -> i + 1);

        // Action
        PolygonVertex v = PolygonVertex.fromAttributes(values);

        // Assert
        assertThat(new double[] {
            v.getSx(), v.getSy(), v.getSz(), v.getSw(), v.getX(), v.getY(), v.getZ(),
            v.getU(), v.getV(), v.getR(), v.getG(), v.getB()}).containsExactly(values);
        for ( int i = 0; i < values.length; i++ ) {
            assertThat(v.getCoord(i)).isEqualTo(values[i]);
        }
        assertThat(v.getCoord(-1)).isZero();
        assertThat(v.getCoord(values.length)).isZero();
    }

    @Test
    void given_emptyValues_when_built_then_everythingIsZero()
    {
        // Action
        ScreenPolygon polygon = new ScreenPolygon();
        ScreenPolygon clipped = ConvexWindowPolygonClipper.clipToHalfSpace(polygon, new HomogeneousHalfSpace());

        // Assert
        assertThat(polygon.getNumberOfVertices()).isZero();
        assertThat(polygon.getMask()).isZero();
        assertThat(polygon.getVertex(0).getSw()).isZero();
        assertThat(clipped.getNumberOfVertices()).isZero();
    }
}
