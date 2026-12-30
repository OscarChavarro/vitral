package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;

/**
What the game changes in the two rooms of DoomMapTest, and the versions which tell what to draw again.
*/
class DoomMapDynamicStateTest
{
    @Test
    void given_aMap_when_itsStateIsMade_then_itHasTheValuesOfTheMap()
    {
        // 1. Arrange
        final DoomMap map = DoomMapTest.twoRooms();

        // Action
        final DoomMapDynamicState state = new DoomMapDynamicState(map);

        // Assert
        assertThat(state.getSectorCount()).isEqualTo(2);
        assertThat(state.getFloorZ(1)).isEqualTo(-16 * FRACUNIT);
        assertThat(state.getCeilingZ(1)).isEqualTo(96 * FRACUNIT);
        assertThat(state.getFloorFlat(1)).isEqualTo("NUKAGE1");
        assertThat(state.getSectorSpecial(1)).isEqualTo(7);
        assertThat(state.getLineSpecial(0)).isZero();
        assertThat(state.getTexture(0, DoomMapDynamicState.LOWER)).isEqualTo("STEP1");
    }

    @Test
    void given_aState_when_whatIsSeenChanges_then_onlyTheVersionOfItsSectorIncreases()
    {
        // 1. Arrange
        final DoomMapDynamicState state = new DoomMapDynamicState(DoomMapTest.twoRooms());
        final int first = state.getVersion(0);
        final int[] versions = new int[5];
        versions[0] = state.getVersion(1);

        // Action: the side 0 is of the sector 1
        state.setFloorZ(1, 0);
        versions[1] = state.getVersion(1);
        state.setCeilingZ(1, 64 * FRACUNIT);
        versions[2] = state.getVersion(1);
        state.setFloorFlat(1, "FLOOR4_8");
        versions[3] = state.getVersion(1);
        state.setTexture(0, DoomMapDynamicState.MIDDLE, "SW1BRCOM");
        versions[4] = state.getVersion(1);

        // Assert
        for ( int i = 1; i < 5; i++ ) {
            assertThat(versions[i]).isGreaterThan(versions[i - 1]);
        }
        assertThat(state.getVersion(0)).isEqualTo(first);
        assertThat(state.getFloorZ(1)).isZero();
        assertThat(state.getCeilingZ(1)).isEqualTo(64 * FRACUNIT);
        assertThat(state.getFloorFlat(1)).isEqualTo("FLOOR4_8");
        assertThat(state.getTexture(0, DoomMapDynamicState.MIDDLE)).isEqualTo("SW1BRCOM");
        assertThat(state.getTexture(0, DoomMapDynamicState.LOWER)).isEqualTo("STEP1");
    }

    @Test
    void given_aState_when_nothingSeenChanges_then_theVersionStays()
    {
        // 1. Arrange
        final DoomMapDynamicState state = new DoomMapDynamicState(DoomMapTest.twoRooms());
        final int version = state.getVersion(1);

        // Action
        state.setFloorZ(1, state.getFloorZ(1));
        state.setCeilingZ(1, state.getCeilingZ(1));
        state.setFloorFlat(1, "NUKAGE1");
        state.setTexture(0, DoomMapDynamicState.LOWER, "STEP1");
        state.setSectorSpecial(1, 9);
        state.setLineSpecial(0, 31);

        // Assert
        assertThat(state.getVersion(1)).isEqualTo(version);
        assertThat(state.getSectorSpecial(1)).isEqualTo(9);
        assertThat(state.getLineSpecial(0)).isEqualTo(31);
    }
}
