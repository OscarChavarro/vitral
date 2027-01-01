package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.homogeneousPolygonClipper;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the clipping of points, segments and polygons against the
canonical view volume, in homogeneous coordinates.
*/
class HomogeneousPolygonClipperTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_points_when_tested_then_onlyThoseInsideTheVolumeAreContained()
    {
        // 1. Arrange
        Vector4Dd inside = new Vector4Dd(0.5, -0.5, 0.2, 1.0);
        Vector4Dd border = new Vector4Dd(2.0, 2.0, -2.0, 2.0);
        Vector4Dd outside = new Vector4Dd(1.5, 0.0, 0.0, 1.0);
        Vector4Dd behind = new Vector4Dd(0.0, 0.0, 0.5, -1.0);

        // Action / Assert
        assertThat(HomogeneousPolygonClipper.contains(inside)).isTrue();
        assertThat(HomogeneousPolygonClipper.contains(border)).isTrue();
        assertThat(HomogeneousPolygonClipper.contains(outside)).isFalse();
        assertThat(HomogeneousPolygonClipper.contains(behind)).isFalse();
    }

    @Test
    void given_segmentInside_when_clipped_then_isKept()
    {
        // 1. Arrange
        Vector4Dd a = new Vector4Dd(-0.5, 0.0, 0.0, 1.0);
        Vector4Dd b = new Vector4Dd(0.5, 0.5, 0.5, 1.0);

        // Action
        Vector4Dd[] clipped = HomogeneousPolygonClipper.clipSegment(a, b);

        // Assert
        assertThat(clipped).isNotNull();
        assertThat(clipped[0].epsilonEquals(a, EPS)).isTrue();
        assertThat(clipped[1].epsilonEquals(b, EPS)).isTrue();
    }

    @Test
    void given_segmentCrossingTwoSides_when_clipped_then_endsAreOnTheBorders()
    {
        // 1. Arrange
        Vector4Dd a = new Vector4Dd(-3.0, 0.0, 0.0, 1.0);
        Vector4Dd b = new Vector4Dd(3.0, 0.0, 0.0, 1.0);

        // Action
        Vector4Dd[] clipped = HomogeneousPolygonClipper.clipSegment(a, b);

        // Assert
        assertThat(clipped).isNotNull();
        assertThat(clipped[0].dividedByW().x()).isCloseTo(-1.0, offset(EPS));
        assertThat(clipped[1].dividedByW().x()).isCloseTo(1.0, offset(EPS));
    }

    @Test
    void given_segmentOutsideOrBehind_when_clipped_then_nothingIsLeft()
    {
        // 1. Arrange
        Vector4Dd a = new Vector4Dd(2.0, 0.0, 0.0, 1.0);
        Vector4Dd b = new Vector4Dd(3.0, 0.5, 0.0, 1.0);
        Vector4Dd c = new Vector4Dd(0.0, 0.0, 0.0, -1.0);
        Vector4Dd d = new Vector4Dd(0.1, 0.0, 0.0, -2.0);

        // Action / Assert
        assertThat(HomogeneousPolygonClipper.clipSegment(a, b)).isNull();
        assertThat(HomogeneousPolygonClipper.clipSegment(c, d)).isNull();
    }

    @Test
    void given_segmentFromBehindTheViewer_when_clipped_then_keepsTheVisiblePart()
    {
        // 1. Arrange
        // From a point behind the viewer (w < 0) to one inside the volume
        Vector4Dd behind = new Vector4Dd(0.0, 0.0, -3.0, -1.0);
        Vector4Dd inside = new Vector4Dd(0.0, 0.0, 0.5, 1.0);

        // Action
        Vector4Dd[] clipped = HomogeneousPolygonClipper.clipSegment(behind, inside);

        // Assert
        assertThat(clipped).isNotNull();
        assertThat(HomogeneousPolygonClipper.contains(clipped[0])).isTrue();
        assertThat(clipped[0].w()).isGreaterThan(0.0);
        assertThat(clipped[0].dividedByW().z()).isCloseTo(-1.0, offset(EPS));
    }

    @Test
    void given_triangleOverACorner_when_clipped_then_onlyItsInsidePartIsLeft()
    {
        // 1. Arrange
        List<Vector4Dd> triangle = new ArrayList<Vector4Dd>();
        triangle.add(new Vector4Dd(0.0, 0.0, 0.0, 1.0));
        triangle.add(new Vector4Dd(3.0, 0.0, 0.0, 1.0));
        triangle.add(new Vector4Dd(0.0, 3.0, 0.0, 1.0));

        // Action
        List<Vector4Dd> clipped = HomogeneousPolygonClipper.clipPolygon(triangle);

        // Assert
        // The triangle minus the parts beyond x = 1 and y = 1: a quad
        // (0,0) (1,0) (1,1) (0,1)
        assertThat(clipped).hasSize(4);
        for ( Vector4Dd v : clipped ) {
            assertThat(HomogeneousPolygonClipper.contains(v)).isTrue();
        }
    }

    @Test
    void given_polygonOutside_when_clipped_then_isEmpty()
    {
        // 1. Arrange
        List<Vector4Dd> triangle = new ArrayList<Vector4Dd>();
        triangle.add(new Vector4Dd(2.0, 2.0, 0.0, 1.0));
        triangle.add(new Vector4Dd(3.0, 2.0, 0.0, 1.0));
        triangle.add(new Vector4Dd(2.0, 3.0, 0.0, 1.0));

        // Action
        List<Vector4Dd> clipped = HomogeneousPolygonClipper.clipPolygon(triangle);

        // Assert
        assertThat(clipped).isEmpty();
    }
}
