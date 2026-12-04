#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"

TEST(CsgMembershipRuleTest, FoldStopsOnlyWhenLaterOperandsCannotChangeIt) {
    // 1. Arrange
    const CsgOperation::Value operations[] = { CsgOperation::UNION, CsgOperation::INTERSECTION,
        CsgOperation::DIFFERENCE };

    // Action / Assert
    for ( int k = 0; k < 3; k++ ) {
        for ( int accumulated = 0; accumulated < 2; accumulated++ ) {
            const BOOLEAN value = accumulated == 1;
            const BOOLEAN unchanged = CsgMembershipRule::combine(operations[k], value, FALSE) == value &&
                CsgMembershipRule::combine(operations[k], value, TRUE) == value;
            EXPECT_EQ(CsgMembershipRule::isDecided(operations[k], value), unchanged);
        }
    }
}

VITRAL_TEST_MAIN()
