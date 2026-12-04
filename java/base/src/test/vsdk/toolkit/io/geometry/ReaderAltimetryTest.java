package vsdk.toolkit.io.geometry;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.environment.geometry.volume.HeightFieldSolid;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectThrow;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.GTestAssertions.removeFile;
import static vsdk.toolkit.GTestAssertions.tempDir;
import static vsdk.toolkit.GTestAssertions.writeFile;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/io/geometry/ReaderAltimetryTest.cpp`;
each test method has the name of its cpp test.
*/
class ReaderAltimetryTest
{
    @Test
    void ReadsGridsAndRejectsMalformedFiles()
    {
        // 1. Arrange
        final String path = tempDir() + "reader_altimetry.alt";
        writeFile(path, "# comment\naltimetry 3 2 # columns rows\n0 1 2\n3 4 5\n");
        final String[] malformed = {"altimetry 3 2\n0 1 2\n3 4\n", "altimetry 3 2\n0 1 2\n3 4 5 6\n",
            "altimetry 1 2\n0\n1\n", "heights 2 2\n0 0 0 0\n", "altimetry 2 2\n0 x 0 0\n"};

        // Action
        HeightFieldSolid solid = ReaderAltimetry.importHeightField(path);

        // Assert
        assertThat(solid).isNotNull();
        expectEq(solid.getColumnCount(), 3);
        expectEq(solid.getRowCount(), 2);
        expectDoubleEq(solid.getHeight(2, 1), 5);
        expectDoubleEq(solid.getMinimum().y(), 0);
        expectDoubleEq(solid.getMaximum().y(), 5);
        expectDoubleEq(solid.getMaximum().x(), 2);
        expectTrue(solid.hasCurrentBlocks());

        for ( int i = 0; i < 5; ++i ) {
            // 1. Arrange
            writeFile(path, malformed[i]);

            // Action / Assert
            expectThrow(VSDKFatalException.class, () -> ReaderAltimetry.importHeightField(path), "" + i);
        }

        removeFile(path);
    }
}
