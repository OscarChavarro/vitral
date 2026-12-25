package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper;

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
        assertThat(contour.vertices.size()).isEqualTo(n);
        _DoubleLinkedListNode<_VertexNode2D> node = contour.vertices.getHead();
        for ( int i = 0; i < n; i++, node = node.next ) {
            assertThat(node.data.x).isEqualTo(v[2*i]);
            assertThat(node.data.y).isEqualTo(v[2*i + 1]);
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
        assertThat(clean.loops).hasSize(2);
        expectContour(corners, 4, clean.loops.get(0));
        assertThat(clean.loops.get(1).vertices.size()).isEqualTo(4);
        double area = 0;
        _DoubleLinkedListNode<_VertexNode2D> node = clean.loops.get(1).vertices.getHead();
        for ( int i = 0; i < 4; i++, node = node.next ) {
            area += 0.5*(node.data.x*node.next.data.y - node.data.y*node.next.data.x);
            assertThat(node.data.x).isIn(0.0, 4.0);
            assertThat(node.data.y).isIn(0.0, 3.0);
        }
        assertThat(area).isCloseTo(12, within(1e-12));
        assertThat(all.loops).hasSize(2);
        expectContour(rectangle, 6, all.loops.get(0));
        expectContour(shifted, 5, all.loops.get(1));
        assertThat(all.loops.get(0).vertices.getHead().next.data.color.r()).isEqualTo(0.25);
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
        assertThat(clean.loops).hasSize(1);
        expectContour(square, 4, clean.loops.get(0));
        assertThat(all.loops).hasSize(5);
        assertThat(all.loops.get(0).vertices.size()).isZero();
        expectContour(segment, 3, all.loops.get(2));
        expectContour(repeated, 3, all.loops.get(3));
        expectContour(square, 1, all.loops.get(4));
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
        expectContour(pentagon, 5, unitScale.loops.get(0));
        expectContour(merged, 4, largeScale.loops.get(0));
    }
}
