// Port of cpp/base/src/test/vsdk/toolkit/io/geometry/ReaderAltimetryTest.cpp
import * as fs from "node:fs";
import { describe, it } from "vitest";
import {
    expectDoubleEq,
    expectEq,
    expectThrow,
    expectTrue,
} from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { VSDKFatalException } from "@vitral/base/vsdk/toolkit/common/VSDKFatalException";
import { ReaderAltimetry } from "../../../../../main/vsdk/toolkit/io/geometry/ReaderAltimetry.js";
import { TEMP_DIR } from "../../ReaderTestPaths.js";

describe("ReaderAltimetryTest", () => {
    it("ReadsGridsAndRejectsMalformedFiles", () => {
        // 1. Arrange
        const path = TEMP_DIR + "reader_altimetry.alt";
        fs.writeFileSync(path, "# comment\naltimetry 3 2 # columns rows\n0 1 2\n3 4 5\n");
        const malformed = [
            "altimetry 3 2\n0 1 2\n3 4\n",
            "altimetry 3 2\n0 1 2\n3 4 5 6\n",
            "altimetry 1 2\n0\n1\n",
            "heights 2 2\n0 0 0 0\n",
            "altimetry 2 2\n0 x 0 0\n",
        ];

        // Action
        const solid = ReaderAltimetry.importHeightField(path);

        // Assert
        expectEq(solid.getColumnCount(), 3);
        expectEq(solid.getRowCount(), 2);
        expectDoubleEq(solid.getHeight(2, 1), 5);
        expectDoubleEq(solid.getMinimum().y(), 0);
        expectDoubleEq(solid.getMaximum().y(), 5);
        expectDoubleEq(solid.getMaximum().x(), 2);
        expectTrue(solid.hasCurrentBlocks());

        // Action / Assert
        for (let i = 0; i < 5; ++i) {
            fs.writeFileSync(path, malformed[i]!);
            expectThrow(VSDKFatalException, () => ReaderAltimetry.importHeightField(path), String(i));
        }

        // Clean up
        fs.rmSync(path);
    });
});
