// Translation of cpp/base/src/test/vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricTest.cpp
import { describe, it } from "vitest";
import { expectEq } from "../../../GTestAssertions.js";
import { LookUpTableTrigonometric } from "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.js";
import { LookUpTableTrigonometricDefs } from "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.js";

describe("LookUpTableTrigonometricTest", () => {
    const FINEANGLES = LookUpTableTrigonometricDefs.FINEANGLES;

    it("finecosineUpToFineanglesIsTheCosineInTheTable", () => {
        for (let an = 0; an < FINEANGLES; an += 37) {
            expectEq(
                LookUpTableTrigonometric.getFinecosine()[an],
                LookUpTableTrigonometric.finecosineUpToFineangles(an),
                String(an),
            );
        }
        expectEq(
            LookUpTableTrigonometric.finesine[FINEANGLES / 4],
            LookUpTableTrigonometric.finecosineUpToFineangles(0),
        );
    });

    it("finecosineOfFineanglesIsTheZeroOfTheOriginalProgram", () => {
        // The original program read the first number of tantoangle, after the sines.
        expectEq(0, LookUpTableTrigonometric.tantoangle[0]);
        expectEq(0, LookUpTableTrigonometric.finecosineUpToFineangles(FINEANGLES));
    });
});
