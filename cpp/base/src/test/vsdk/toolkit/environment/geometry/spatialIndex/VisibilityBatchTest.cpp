#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/VisibilityBatch.h"

TEST(VisibilityBatchTest, given_severalRequests_when_adding_then_theirPairsFollowEachOther) {
    // Arrange
    VisibilityBatch batch;

    // Act
    for ( int i = 0; i < 7; i++ ) {
        EXPECT_EQ(i, batch.addNode(Vector3Dd(i, 0, 0)));
    }
    batch.addRequest(VisibilityRequest(0, 3, 3, 4));
    batch.addRequest(VisibilityRequest(3, 4, 0, 3));
    batch.addRequest(VisibilityRequest(0, 1, 1, 1));

    // Assert
    EXPECT_EQ(3, batch.getNumberOfRequests());
    EXPECT_EQ(0, batch.getRequest(0).getFirstPair());
    EXPECT_EQ(12, batch.getRequest(1).getFirstPair());
    EXPECT_EQ(24, batch.getRequest(2).getFirstPair());
    EXPECT_EQ(25, batch.getNumberOfPairs());
    EXPECT_EQ(6.0, batch.getNode(6).x());
}

TEST(VisibilityBatchTest, given_bitsInSeveralWords_when_setting_then_onlyThoseChange) {
    // Arrange
    VisibilityBatch batch;
    batch.addRequest(VisibilityRequest(0, 10, 0, 10));

    // Act
    batch.setWanted(31);
    batch.setWanted(32);
    batch.setVisible(99);

    // Assert
    EXPECT_EQ(4, batch.getWantedWords().size());
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_EQ(i == 31 || i == 32, batch.isWanted(i));
        EXPECT_EQ(i == 99, batch.isVisible(i));
    }
}

TEST(VisibilityBatchTest, given_usedBatch_when_clearing_then_nothingIsLeft) {
    // Arrange
    VisibilityBatch batch;
    batch.addNode(Vector3Dd(1, 2, 3));
    batch.addRequest(VisibilityRequest(0, 1, 0, 1));
    batch.setWanted(0);
    batch.setVisible(0);

    // Act
    batch.clear();
    batch.addRequest(VisibilityRequest(0, 1, 0, 1));

    // Assert
    EXPECT_EQ(0, batch.getNumberOfNodes());
    EXPECT_EQ(1, batch.getNumberOfPairs());
    EXPECT_FALSE(batch.isWanted(0));
    EXPECT_FALSE(batch.isVisible(0));
}

TEST(VisibilityBatchTest, given_newRequest_when_reading_then_excludesNothing) {
    // Act
    const VisibilityRequest request(0, 2, 2, 3);

    // Assert
    EXPECT_EQ(6, request.getNumberOfPairs());
    for ( int i = 0; i < VisibilityRequest::NUMBER_OF_EXCLUDED_FACES; i++ ) {
        EXPECT_EQ(-1, request.getExcludedFace(i));
    }
    for ( int i = 0; i < VisibilityRequest::NUMBER_OF_EXCLUDED_INTERVALS; i++ ) {
        EXPECT_GT(request.getExcludedFirstFace(i), request.getExcludedLastFace(i));
    }
}
