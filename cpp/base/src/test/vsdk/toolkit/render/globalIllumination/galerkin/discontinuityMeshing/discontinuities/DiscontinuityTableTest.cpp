#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"

/**
The discontinuity segments, the shadow regions and the table that keeps them.
*/
namespace {

Polygon2D *
square(double x0, double y0, double x1, double y1) {
    Polygon2D *result = new Polygon2D();
    result->addVertex(x0, y0);
    result->addVertex(x1, y0);
    result->addVertex(x1, y1);
    result->addVertex(x0, y1);
    return result;
}

} // namespace

TEST(DiscontinuityTableTest, segmentsCompareByTypeLevelSourceGeneratorAndEnds) {
    // Arrange: ascending
    const Vector2Dd o(0, 0);
    const Vector2Dd x(1, 0);
    const Vector2Dd y(0, 1);
    java::ArrayList<DiscontinuitySegment> ordered;
    ordered.add(DiscontinuitySegment(x, x, DiscontinuitySegment::Type::D0, 9, 9, 9));
    ordered.add(DiscontinuitySegment(x, x, DiscontinuitySegment::Type::VE, 1, 9, 9));
    ordered.add(DiscontinuitySegment(x, x, DiscontinuitySegment::Type::VE, 2, 3, 9));
    ordered.add(DiscontinuitySegment(x, x, DiscontinuitySegment::Type::VE, 2, 4, 1));
    ordered.add(DiscontinuitySegment(o, o, DiscontinuitySegment::Type::VE, 2, 4, 2));
    ordered.add(DiscontinuitySegment(o, y, DiscontinuitySegment::Type::VE, 2, 4, 2));
    ordered.add(DiscontinuitySegment(o, x, DiscontinuitySegment::Type::VE, 2, 4, 2));
    ordered.add(DiscontinuitySegment(y, o, DiscontinuitySegment::Type::VE, 2, 4, 2));
    ordered.add(DiscontinuitySegment(x, o, DiscontinuitySegment::Type::VE, 2, 4, 2));

    // Act / Assert: a total order
    for ( int i = 0; i < ordered.size(); i++ ) {
        for ( int j = 0; j < ordered.size(); j++ ) {
            const int expected = i < j ? -1 : (i == j ? 0 : 1);
            EXPECT_EQ(expected, ordered.get(i).compareTo(ordered.get(j)));
        }
    }
}

TEST(DiscontinuityTableTest, withEndsKeepsWhatGeneratedTheSegment) {
    // Arrange
    const DiscontinuitySegment empty;
    const DiscontinuitySegment segment(
        Vector2Dd(0, 0), Vector2Dd(1, 0), DiscontinuitySegment::Type::EV, 2, 5, 7);

    // Act
    const DiscontinuitySegment moved = segment.withEnds(Vector2Dd(3, 4), Vector2Dd(5, 6));

    // Assert
    EXPECT_DOUBLE_EQ(3.0, moved.getStart().x());
    EXPECT_DOUBLE_EQ(6.0, moved.getEnd().y());
    EXPECT_TRUE(moved.getType() == DiscontinuitySegment::Type::EV);
    EXPECT_EQ(2, moved.getLevel());
    EXPECT_EQ(5, moved.getSource());
    EXPECT_EQ(7, moved.getGenerator());
    EXPECT_EQ(-1, empty.getSource());
    EXPECT_EQ(-1, empty.getGenerator());
}

TEST(DiscontinuityTableTest, regionsClassifyPointsAndTheirBoundariesArePartial) {
    // Arrange: an umbra inside a penumbra
    const ShadowRegions regions(square(1, 1, 2, 2), square(0, 0, 3, 3));
    const ShadowRegions unclassified;

    // Act / Assert
    EXPECT_TRUE(regions.isClassified());
    EXPECT_TRUE(regions.classify(Vector2Dd(1.5, 1.5), 1.0e-9) == ShadowRegions::Visibility::OCCLUDED);
    EXPECT_TRUE(regions.classify(Vector2Dd(1.0, 1.5), 1.0e-9) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(regions.classify(Vector2Dd(0.5, 1.5), 1.0e-9) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(regions.classify(Vector2Dd(3.0, 1.5), 1.0e-9) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(regions.classify(Vector2Dd(3.5, 1.5), 1.0e-9) == ShadowRegions::Visibility::VISIBLE);
    EXPECT_TRUE(PlanarPolygonClipper::hasArea(*regions.getUmbra()) && PlanarPolygonClipper::hasArea(*regions.getPenumbra()));
    EXPECT_FALSE(unclassified.isClassified());
    EXPECT_TRUE(unclassified.classify(Vector2Dd(3.5, 1.5), 1.0e-9) == ShadowRegions::Visibility::PARTIAL);
}

TEST(DiscontinuityTableTest, theTableCountsTheUnclassifiedPairsByCause) {
    // Arrange
    DiscontinuityTable table;

    // Act
    table.setRegions(1, new ShadowRegions(square(1, 1, 2, 2), square(0, 0, 3, 3)));
    table.setUnclassified(3, DiscontinuityTable::UnclassifiedCause::TOO_MANY_OCCLUDERS);
    table.setUnclassified(4, DiscontinuityTable::UnclassifiedCause::CLIP_ABANDONED);
    table.setUnclassified(5, DiscontinuityTable::UnclassifiedCause::CLIP_ABANDONED);

    // Assert
    EXPECT_TRUE(table.getRegions(-1) == nullptr);
    EXPECT_TRUE(table.getRegions(0) == nullptr);
    EXPECT_TRUE(table.getRegions(1)->isClassified());
    EXPECT_FALSE(table.getRegions(3)->isClassified());
    EXPECT_TRUE(table.getRegions(6) == nullptr);
    EXPECT_EQ(3, table.getUnclassifiedPairs());
    EXPECT_EQ(1, table.getUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause::TOO_MANY_OCCLUDERS));
    EXPECT_EQ(2, table.getUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause::CLIP_ABANDONED));
    EXPECT_EQ(0, table.getUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause::TOO_MANY_SEGMENTS));
}
