package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgMembershipRuleTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgMembershipRuleTest
{
    @Test
    void FoldStopsOnlyWhenLaterOperandsCannotChangeIt()
    {
        // 1. Arrange
        final CsgOperation[] operations = { CsgOperation.UNION, CsgOperation.INTERSECTION,
            CsgOperation.DIFFERENCE };

        for ( int k = 0; k < 3; k++ ) {
            for ( int accumulated = 0; accumulated < 2; accumulated++ ) {
                final boolean value = accumulated == 1;

                // Action
                final boolean unchanged = CsgMembershipRule.combine(operations[k], value, false) == value &&
                    CsgMembershipRule.combine(operations[k], value, true) == value;

                // Assert
                expectEq(CsgMembershipRule.isDecided(operations[k], value), unchanged);
            }
        }
    }
}
