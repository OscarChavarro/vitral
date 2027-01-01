package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class _Polygon2DWATest
{
    private static void addVertices(Polygon2D polygon, double[] v, int n)
    {
        for ( int i = 0; i < n; i++ ) {
            polygon.addVertex(v[2*i], v[2*i + 1], 0.25*i, 0.5, 1);
        }
    }

    private static void expectContour(double[] v, int n, _Polygon2DContourWA contour)
    {
        assertThat(contour.getVertices().size()).isEqualTo(n);
        _DoubleLinkedListNode<_VertexNode2D> node = contour.getVertices().getHead();
        for ( int i = 0; i < n; i++, node = node.getNext() ) {
            assertThat(node.getData().getX()).isEqualTo(v[2*i]);
            assertThat(node.getData().getY()).isEqualTo(v[2*i + 1]);
        }
    }

    @Test
    void given_repeatedAndCollinearVertices_when_copiedClean_then_onlyTheCornersRemain()
    {
        // 1. Arrange
        // The rectangle starts at a corner, and then in the middle of a side
        double[] rectangle = {0, 0, 2, 0, 4, 0, 4, 0, 4, 3, 0, 3};
        double[] corners = {0, 0, 4, 0, 4, 3, 0, 3};
        double[] shifted = {2, 0, 4, 0, 4, 3, 0, 3, 0, 0};
        Polygon2D polygon = new Polygon2D();
        addVertices(polygon, rectangle, 6);
        polygon.nextLoop();
        addVertices(polygon, shifted, 5);

        // Action
        _Polygon2DWA clean = new _Polygon2DWA(polygon, true);
        _Polygon2DWA all = new _Polygon2DWA(polygon, false);

        // Assert
        assertThat(clean.getLoops()).hasSize(2);
        expectContour(corners, 4, clean.getLoops().get(0));
        assertThat(clean.getLoops().get(1).getVertices().size()).isEqualTo(4);
        double area = 0;
        _DoubleLinkedListNode<_VertexNode2D> node = clean.getLoops().get(1).getVertices().getHead();
        for ( int i = 0; i < 4; i++, node = node.getNext() ) {
            area += 0.5*(node.getData().getX()*node.getNext().getData().getY() - node.getData().getY()*node.getNext().getData().getX());
            assertThat(node.getData().getX()).isIn(0.0, 4.0);
            assertThat(node.getData().getY()).isIn(0.0, 3.0);
        }
        assertThat(area).isCloseTo(12, within(1e-12));
        assertThat(all.getLoops()).hasSize(2);
        expectContour(rectangle, 6, all.getLoops().get(0));
        expectContour(shifted, 5, all.getLoops().get(1));
        assertThat(all.getLoops().get(0).getVertices().getHead().getNext().getData().getColor().r()).isEqualTo(0.25);
    }

    @Test
    void given_contoursWithoutArea_when_copiedClean_then_theyAreNotCopied()
    {
        // 1. Arrange
        double[] square = {0, 0, 1, 0, 1, 1, 0, 1};
        double[] segment = {5, 0, 6, 0, 7, 0};
        double[] repeated = {5, 5, 5, 5, 5, 5};
        Polygon2D polygon = new Polygon2D();
        // The first contour is empty
        polygon.nextLoop();
        addVertices(polygon, square, 4);
        polygon.nextLoop();
        addVertices(polygon, segment, 3);
        polygon.nextLoop();
        addVertices(polygon, repeated, 3);
        polygon.nextLoop();
        addVertices(polygon, square, 1);

        // Action
        _Polygon2DWA clean = new _Polygon2DWA(polygon, true);
        _Polygon2DWA all = new _Polygon2DWA(polygon, false);

        // Assert
        assertThat(clean.getLoops()).hasSize(1);
        expectContour(square, 4, clean.getLoops().get(0));
        assertThat(all.getLoops()).hasSize(5);
        assertThat(all.getLoops().get(0).getVertices().size()).isZero();
        expectContour(segment, 3, all.getLoops().get(2));
        expectContour(repeated, 3, all.getLoops().get(3));
        expectContour(square, 1, all.getLoops().get(4));
    }

    /** The distance to merge two vertices is a fraction of the scale. */
    @Test
    void given_aLargeScale_when_copiedClean_then_theNearVerticesAreMerged()
    {
        // 1. Arrange
        double[] pentagon = {0, 0, 4, 0, 4.05, 0.05, 4, 4, 0, 4};
        double[] merged = {0, 0, 4, 0, 4, 4, 0, 4};
        Polygon2D polygon = new Polygon2D();
        addVertices(polygon, pentagon, 5);

        // Action
        _Polygon2DWA unitScale = new _Polygon2DWA(polygon, true);
        _Polygon2DWA largeScale = new _Polygon2DWA(polygon, true, 1000);

        // Assert
        expectContour(pentagon, 5, unitScale.getLoops().get(0));
        expectContour(merged, 4, largeScale.getLoops().get(0));
    }
}
