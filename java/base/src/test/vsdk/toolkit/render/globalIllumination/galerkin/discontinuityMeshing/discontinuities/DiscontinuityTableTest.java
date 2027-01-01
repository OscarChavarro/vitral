package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.planarPolygonClipper.PlanarPolygonClipper;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The discontinuity segments, the shadow regions and the table that keeps them.
*/
class DiscontinuityTableTest {
    private static Polygon2D square(double x0, double y0, double x1, double y1) {
        Polygon2D result = new Polygon2D();
        result.addVertex(x0, y0);
        result.addVertex(x1, y0);
        result.addVertex(x1, y1);
        result.addVertex(x0, y1);
        return result;
    }

    @Test
    void segmentsCompareByTypeLevelSourceGeneratorAndEnds() {
        // Arrange: ascending
        final Vector2Dd o = new Vector2Dd(0, 0);
        final Vector2Dd x = new Vector2Dd(1, 0);
        final Vector2Dd y = new Vector2Dd(0, 1);
        ArrayList<DiscontinuitySegment> ordered = new ArrayList<>();
        ordered.add(new DiscontinuitySegment(x, x, DiscontinuitySegment.Type.D0, 9, 9, 9));
        ordered.add(new DiscontinuitySegment(x, x, DiscontinuitySegment.Type.VE, 1, 9, 9));
        ordered.add(new DiscontinuitySegment(x, x, DiscontinuitySegment.Type.VE, 2, 3, 9));
        ordered.add(new DiscontinuitySegment(x, x, DiscontinuitySegment.Type.VE, 2, 4, 1));
        ordered.add(new DiscontinuitySegment(o, o, DiscontinuitySegment.Type.VE, 2, 4, 2));
        ordered.add(new DiscontinuitySegment(o, y, DiscontinuitySegment.Type.VE, 2, 4, 2));
        ordered.add(new DiscontinuitySegment(o, x, DiscontinuitySegment.Type.VE, 2, 4, 2));
        ordered.add(new DiscontinuitySegment(y, o, DiscontinuitySegment.Type.VE, 2, 4, 2));
        ordered.add(new DiscontinuitySegment(x, o, DiscontinuitySegment.Type.VE, 2, 4, 2));

        // Act / Assert: a total order
        for ( int i = 0; i < ordered.size(); i++ ) {
            for ( int j = 0; j < ordered.size(); j++ ) {
                final int expected = i < j ? -1 : (i == j ? 0 : 1);
                expectEq(expected, ordered.get(i).compareTo(ordered.get(j)));
            }
        }
    }

    @Test
    void withEndsKeepsWhatGeneratedTheSegment() {
        // Arrange
        final DiscontinuitySegment empty = new DiscontinuitySegment();
        final DiscontinuitySegment segment = new DiscontinuitySegment(
            new Vector2Dd(0, 0), new Vector2Dd(1, 0), DiscontinuitySegment.Type.EV, 2, 5, 7);

        // Act
        final DiscontinuitySegment moved = segment.withEnds(new Vector2Dd(3, 4), new Vector2Dd(5, 6));

        // Assert
        expectDoubleEq(3.0, moved.getStart().x());
        expectDoubleEq(6.0, moved.getEnd().y());
        expectTrue(moved.getType() == DiscontinuitySegment.Type.EV);
        expectEq(2, moved.getLevel());
        expectEq(5, moved.getSource());
        expectEq(7, moved.getGenerator());
        expectEq(-1, empty.getSource());
        expectEq(-1, empty.getGenerator());
    }

    @Test
    void regionsClassifyPointsAndTheirBoundariesArePartial() {
        // Arrange: an umbra inside a penumbra
        final ShadowRegions regions = new ShadowRegions(square(1, 1, 2, 2), square(0, 0, 3, 3));
        final ShadowRegions unclassified = new ShadowRegions();

        // Act / Assert
        expectTrue(regions.isClassified());
        expectTrue(regions.classify(new Vector2Dd(1.5, 1.5), 1.0e-9) == ShadowRegions.Visibility.OCCLUDED);
        expectTrue(regions.classify(new Vector2Dd(1.0, 1.5), 1.0e-9) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(regions.classify(new Vector2Dd(0.5, 1.5), 1.0e-9) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(regions.classify(new Vector2Dd(3.0, 1.5), 1.0e-9) == ShadowRegions.Visibility.PARTIAL);
        expectTrue(regions.classify(new Vector2Dd(3.5, 1.5), 1.0e-9) == ShadowRegions.Visibility.VISIBLE);
        expectTrue(PlanarPolygonClipper.hasArea(regions.getUmbra()) && PlanarPolygonClipper.hasArea(regions.getPenumbra()));
        expectFalse(unclassified.isClassified());
        expectTrue(unclassified.classify(new Vector2Dd(3.5, 1.5), 1.0e-9) == ShadowRegions.Visibility.PARTIAL);
    }

    @Test
    void theTableCountsTheUnclassifiedPairsByCause() {
        // Arrange
        DiscontinuityTable table = new DiscontinuityTable();

        // Act
        table.setRegions(1, new ShadowRegions(square(1, 1, 2, 2), square(0, 0, 3, 3)));
        table.setUnclassified(3, DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS);
        table.setUnclassified(4, DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);
        table.setUnclassified(5, DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED);

        // Assert
        expectTrue(table.getRegions(-1) == null);
        expectTrue(table.getRegions(0) == null);
        expectTrue(table.getRegions(1).isClassified());
        expectFalse(table.getRegions(3).isClassified());
        expectTrue(table.getRegions(6) == null);
        expectEq(3, table.getUnclassifiedPairs());
        expectEq(1, table.getUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS));
        expectEq(2, table.getUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED));
        expectEq(0, table.getUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_SEGMENTS));
    }
}
