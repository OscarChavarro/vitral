// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgMembershipRuleTest.cpp
import { describe, it } from "vitest";
import { expectEq } from "../../../GTestAssertions.js";
import { CsgMembershipRule } from "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";

describe("CsgMembershipRuleTest", () => {
    it("FoldStopsOnlyWhenLaterOperandsCannotChangeIt", () => {
        // 1. Arrange
        const operations: CsgOperation[] = [CsgOperation.UNION, CsgOperation.INTERSECTION, CsgOperation.DIFFERENCE];

        // Action / Assert
        for (let k = 0; k < 3; k++) {
            for (let accumulated = 0; accumulated < 2; accumulated++) {
                const value = accumulated === 1;
                const unchanged =
                    CsgMembershipRule.combine(operations[k], value, false) === value &&
                    CsgMembershipRule.combine(operations[k], value, true) === value;
                expectEq(CsgMembershipRule.isDecided(operations[k], value), unchanged);
            }
        }
    });
});
