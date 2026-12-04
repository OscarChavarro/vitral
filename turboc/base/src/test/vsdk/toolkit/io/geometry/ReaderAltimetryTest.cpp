#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <stdio.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/io/geometry/ReaderAltimetry.h"

TEST(ReaderAltimetryTest, ReadsGrids) {
    // 1. Arrange
    const String path = vitralTestTempDir() + "reader_altimetry.alt";
    FILE* file = fopen(path.c_str(), "w");
    ASSERT_NE(NULL, file);
    fputs("# comment\naltimetry 3 2 # columns rows\n0 1 2\n3 4 5\n", file);
    fclose(file);

    // Action
    HeightFieldSolid* solid = ReaderAltimetry::importHeightField(path.c_str());

    // Assert
    ASSERT_NE(NULL, solid);
    EXPECT_EQ(solid->getColumnCount(), 3);
    EXPECT_EQ(solid->getRowCount(), 2);
    EXPECT_DOUBLE_EQ(solid->getHeight(2, 1), 5);
    EXPECT_DOUBLE_EQ(solid->getMinimum().y(), 0);
    EXPECT_DOUBLE_EQ(solid->getMaximum().y(), 5);
    EXPECT_DOUBLE_EQ(solid->getMaximum().x(), 2);
    EXPECT_TRUE(solid->hasCurrentBlocks());
    delete solid;
    remove(path.c_str());
}

TEST(ReaderAltimetryTest, RejectsMalformedFiles) {
    // 1. Arrange
    const String path = vitralTestTempDir() + "reader_altimetry_malformed.alt";
    FILE* file;
    const char* malformed[5] = {"altimetry 3 2\n0 1 2\n3 4\n", "altimetry 3 2\n0 1 2\n3 4 5 6\n",
        "altimetry 1 2\n0\n1\n", "heights 2 2\n0 0 0 0\n", "altimetry 2 2\n0 x 0 0\n"};

    // Action / Assert
    for (int i = 0; i < 5; ++i) {
        file = fopen(path.c_str(), "w");
        ASSERT_NE(NULL, file);
        fputs(malformed[i], file);
        fclose(file);
        EXPECT_THROW(ReaderAltimetry::importHeightField(path.c_str()), VSDKFatalException);
    }
    remove(path.c_str());
}

VITRAL_TEST_MAIN()
