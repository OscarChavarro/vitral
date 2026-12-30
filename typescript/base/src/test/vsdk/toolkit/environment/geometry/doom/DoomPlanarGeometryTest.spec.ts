// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometryTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNear } from "../../../GTestAssertions.js";
import { Bounds2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomDirectedLine } from "vsdk/toolkit/environment/geometry/doom/DoomDirectedLine.js";
import { DoomPlanarGeometry } from "vsdk/toolkit/environment/geometry/doom/DoomPlanarGeometry.js";
import { FixedPointDefs } from "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { LookUpTableTrigonometricDefs } from "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.js";

/**
The C++ `angle_t` sums are unsigned: `>>> 0` here.
*/
describe("DoomPlanarGeometryTest", () => {
    const FRACUNIT = FixedPointDefs.FRACUNIT;
    const ANG45 = LookUpTableTrigonometricDefs.ANG45;
    const ANG90 = LookUpTableTrigonometricDefs.ANG90;
    const ANG180 = LookUpTableTrigonometricDefs.ANG180;

    it("PointToAngleGivesTheAnglesOfTheAxesAndTheDiagonals", () => {
        expectEq(0, DoomPlanarGeometry.pointToAngle(0, 0, FRACUNIT, 0));
        expectEq((ANG90 - 1) >>> 0, DoomPlanarGeometry.pointToAngle(0, 0, 0, FRACUNIT));
        expectEq(ANG180 >>> 0, (DoomPlanarGeometry.pointToAngle(0, 0, -FRACUNIT, 0) + 1) >>> 0);
        expectNear(ANG45, DoomPlanarGeometry.pointToAngle(0, 0, FRACUNIT, FRACUNIT), 1 << 20);
        // The same point
        expectEq(0, DoomPlanarGeometry.pointToAngle(FRACUNIT, FRACUNIT, FRACUNIT, FRACUNIT));
    });

    it("AproxDistanceAddsHalfTheShorterSide", () => {
        expectEq(6 * FRACUNIT, DoomPlanarGeometry.aproxDistance(3 * FRACUNIT, -4 * FRACUNIT) + FRACUNIT / 2);
        expectEq(10 * FRACUNIT, DoomPlanarGeometry.aproxDistance(-10 * FRACUNIT, 0));
    });

    it("ClassifiesLinesAndBoxes", () => {
        // Arrange: the line from (0, 0) to (0, 64), whose front is the east
        const dy = 64 * FRACUNIT;
        const east = new Bounds2Di(new Vector2Di(8 * FRACUNIT, 0), new Vector2Di(24 * FRACUNIT, 16 * FRACUNIT));
        const west = new Bounds2Di(new Vector2Di(-24 * FRACUNIT, 0), new Vector2Di(-8 * FRACUNIT, 16 * FRACUNIT));
        const across = new Bounds2Di(new Vector2Di(-8 * FRACUNIT, 0), new Vector2Di(8 * FRACUNIT, 16 * FRACUNIT));

        // Action
        const slope = DoomPlanarGeometry.slopeOf(0, dy);

        // Assert
        expectEq(DoomPlanarGeometry.VERTICAL, slope);
        expectEq(DoomPlanarGeometry.HORIZONTAL, DoomPlanarGeometry.slopeOf(dy, 0));
        expectEq(DoomPlanarGeometry.POSITIVE, DoomPlanarGeometry.slopeOf(dy, dy));
        expectEq(DoomPlanarGeometry.NEGATIVE, DoomPlanarGeometry.slopeOf(dy, -dy));
        expectEq(0, DoomPlanarGeometry.boxOnLineSide(east, 0, 0, 0, dy, slope));
        expectEq(1, DoomPlanarGeometry.boxOnLineSide(west, 0, 0, 0, dy, slope));
        expectEq(-1, DoomPlanarGeometry.boxOnLineSide(across, 0, 0, 0, dy, slope));
        expectEq(0, DoomPlanarGeometry.pointOnLineSide(FRACUNIT, FRACUNIT, 0, 0, 0, dy));
        expectEq(1, DoomPlanarGeometry.pointOnSide(-FRACUNIT, FRACUNIT, 0, 0, 0, dy));
    });

    it("InterceptVectorIsTheFractionOfTheFirstLine", () => {
        // Arrange: a trace from (0, 0) to (10, 0) and the line x = 5
        const trace = new DoomDirectedLine(0, 0, 10 * FRACUNIT, 0);
        const wall = new DoomDirectedLine(5 * FRACUNIT, -FRACUNIT, 0, 2 * FRACUNIT);

        // Action
        const fraction = DoomPlanarGeometry.interceptVector(trace, wall);

        // Assert
        expectEq(FRACUNIT / 2, fraction);
        expectEq(0, DoomPlanarGeometry.pointOnDivlineSide(FRACUNIT, -FRACUNIT, trace));
        expectEq(1, DoomPlanarGeometry.pointOnDivlineSide(FRACUNIT, FRACUNIT, trace));
    });
});
