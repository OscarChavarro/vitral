package vsdk.toolkit.environment.geometry.surface.polygon;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.dataStructures.BinaryTreeNode;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.Vertex2D;

import static org.assertj.core.api.Assertions.assertThat;

class Polygon2DTest
{
    /** Polygon with a square contour for each center and half side. */
    private static Polygon2D buildSquares(double... centersAndHalfSides)
    {
        Polygon2D polygon = new Polygon2D();
        for ( int i = 0; i < centersAndHalfSides.length; i += 2 ) {
            double x = centersAndHalfSides[i];
            double h = centersAndHalfSides[i+1];
            if ( i > 0 ) {
                polygon.nextLoop();
            }
            polygon.addVertex(x - h, -h);
            polygon.addVertex(x + h, -h);
            polygon.addVertex(x + h, h);
            polygon.addVertex(x - h, h);
        }
        return polygon;
    }

    private static void collect(BinaryTreeNode<_Polygon2DContour> node, List<_Polygon2DContour> contours)
    {
        if ( node == null ) {
            return;
        }
        contours.add(node.getData());
        collect(node.getChild(), contours);
        collect(node.getSibling(), contours);
    }

    @ParameterizedTest
    @CsvSource({ "0, 1, 2, 3", "3, 2, 1, 0", "2, 0, 3, 1", "1, 3, 0, 2" })
    void given_nestedContours_when_classified_then_theHolesHaveTheirExterior(
        int outer, int hole, int island, int holeOfIsland)
    {
        // 1. Arrange
        double[] halfSides = new double[4];
        halfSides[outer] = 4;
        halfSides[hole] = 3;
        halfSides[island] = 2;
        halfSides[holeOfIsland] = 1;
        Polygon2D polygon = buildSquares(0, halfSides[0], 0, halfSides[1],
            0, halfSides[2], 0, halfSides[3], 20, 1);

        // Action
        polygon.classifyContourHoles();

        // Assert
        List<_Polygon2DContour> loops = polygon.getLoops();
        List<_Polygon2DContour> inTree = new ArrayList<>();
        collect(polygon.getHeadNode().getChild(), inTree);
        assertThat(loops.get(outer).getExteriorContour()).isNull();
        assertThat(loops.get(hole).getExteriorContour()).isSameAs(loops.get(outer));
        assertThat(loops.get(island).getExteriorContour()).isNull();
        assertThat(loops.get(holeOfIsland).getExteriorContour()).isSameAs(loops.get(island));
        assertThat(loops.get(4).getExteriorContour()).isNull();
        assertThat(polygon.getHeadNode().getData()).isNull();
        assertThat(inTree).containsExactlyInAnyOrderElementsOf(loops);
    }

    @Test
    void given_aContourWithAHole_when_erased_then_theHoleIsErasedToo()
    {
        // 1. Arrange
        Polygon2D polygon = buildSquares(0, 1, 20, 2, 20, 3);
        polygon.classifyContourHoles();
        _Polygon2DContour first = polygon.getLoops().get(0);

        // Action
        polygon.eraseLastLoop();
        polygon.eraseLastLoop();
        polygon.addVertex(7, 7);

        // Assert
        assertThat(polygon.getLoops()).containsExactly(first);
        assertThat(first.getVertices()).hasSize(5);
    }

    @Test
    void given_aHoleOfAnIsland_when_theContourAroundIsErased_then_itIsNotAHole()
    {
        // 1. Arrange
        // Island, its hole, exterior, and the hole which contains the island
        Polygon2D polygon = buildSquares(0, 2, 0, 1, 0, 4, 0, 3);
        polygon.classifyContourHoles();

        // Action
        polygon.eraseLastLoop();

        // Assert
        List<_Polygon2DContour> loops = polygon.getLoops();
        assertThat(loops).hasSize(3);
        assertThat(loops.get(0).getExteriorContour()).isSameAs(loops.get(2));
        assertThat(loops.get(1).getExteriorContour()).isNull();
        assertThat(loops.get(2).getExteriorContour()).isNull();
    }

    @ParameterizedTest
    @CsvSource({
        "0, 0, 1", "0.9, -0.9, 1", "-3, 0, -1", "3, 0, -1", "0, 3, -1", "3, 1, -1", "-3, 1, -1",
        "1, 0, 0", "-1, 0.5, 0", "0, 1, 0", "0.5, -1, 0", "1, 1, 0", "-1, -1, 0"
    })
    void given_aPoint_when_comparedWithAContour_then_itIsInsideOutsideOrOnIt(
        double x, double y, int expected)
    {
        // 1. Arrange
        List<Vertex2D> contour = buildSquares(0, 1).getLoops().get(0).getVertices();

        // Action
        byte side = Polygon2D.isPointInsideContour(new Vertex2D(x, y), contour);
        byte sideOfALine = Polygon2D.isPointInsideContour(new Vertex2D(x, y), contour.subList(0, 2));

        // Assert
        assertThat((int)side).isEqualTo(expected);
        assertThat((int)sideOfALine).isEqualTo(-1);
    }

    @Test
    void given_contours_when_inverted_then_theirVerticesAreInTheOppositeOrder()
    {
        // 1. Arrange
        Polygon2D polygon = new Polygon2D();
        polygon.addVertex(1, 2, 0.1, 0.2, 0.3);
        polygon.addVertex(3, 4);
        polygon.pushVertex(5, 6);

        // Action
        polygon.invert();

        // Assert
        assertThat(polygon.getLoops().get(0).getVertices()).extracting(v -> v.getX()).containsExactly(3.0, 1.0, 5.0);
        assertThat(polygon.getLoops().get(0).getVertices().get(1).getColor().g()).isEqualTo(0.2);
        assertThat(polygon.getLoops().get(0).getVertices().get(1).toString()).isEqualTo("<1.00, 2.00>");
    }

    @Test
    void given_contours_when_askingTheBox_then_itContainsThem()
    {
        // 1. Arrange
        Polygon2D polygon = buildSquares(-5, 1, -10, 2);

        // Action
        double[] minMax = polygon.getMinMax();
        double[] contourMinMax = polygon.getLoops().get(1).getMinMax();
        double[] emptyMinMax = new _Polygon2DContour().getMinMax();

        // Assert
        assertThat(minMax).containsExactly(-12, -2, 0, -4, 2, 0);
        assertThat(contourMinMax).containsExactly(-12, -2, 0, -8, 2, 0);
        assertThat(emptyMinMax[0]).isGreaterThan(emptyMinMax[3]);
        assertThat(polygon.getLoops().get(1).calcMinMaxArea(false)).isEqualTo(16);
        assertThat(polygon.getLoops().get(0)).isLessThan(polygon.getLoops().get(1));
        assertThat(polygon.getLoops().get(1)).isGreaterThan(polygon.getLoops().get(0));
        assertThat(polygon.getLoops().get(0)).isEqualByComparingTo(polygon.getLoops().get(0));
    }

    @Test
    void given_aPolygonInThePlane_when_aRayIsTraced_then_itIsNotHit()
    {
        // 1. Arrange
        Polygon2D polygon = buildSquares(0, 1);
        Ray ray = new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1));

        // Action
        boolean hit = polygon.doIntersectionFirstHit(ray, new RayHit());

        // Assert
        assertThat(hit).isFalse();
        assertThat(polygon.doIntersectionFirstHit(ray)).isNull();
    }
}
