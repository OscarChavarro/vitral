package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static org.assertj.core.api.Assertions.assertThat;

class DoomMapThingTypeTest
{
    @Test
    void given_numbersOfTheThingsLump_when_typed_then_theTypeAndItsCategory()
    {
        // Arrange
        final int[] numbers = {1, 11, 14, 3001, 2035, 2012, 13, 34, 89};

        // Action
        DoomMapThingType[] types = new DoomMapThingType[numbers.length];
        for ( int i = 0; i < numbers.length; i++ ) {
            types[i] = DoomMapThingType.of(numbers[i]);
        }

        // Assert
        assertThat(types).containsExactly(DoomMapThingType.PLAYER_1_START, DoomMapThingType.DEATHMATCH_START,
            DoomMapThingType.TELEPORT_DESTINATION, DoomMapThingType.IMP, DoomMapThingType.BARREL,
            DoomMapThingType.MEDIKIT, DoomMapThingType.RED_KEYCARD, DoomMapThingType.CANDLE,
            DoomMapThingType.MONSTER_SPAWNER);
        assertThat(types[0].getCategory()).isEqualTo(DoomMapThingCategory.PLAYER_START);
        assertThat(types[3].getCategory()).isEqualTo(DoomMapThingCategory.MONSTER);
        assertThat(types[4].getCategory()).isEqualTo(DoomMapThingCategory.OBSTACLE);
        assertThat(types[5].getCategory()).isEqualTo(DoomMapThingCategory.HEALTH);
        assertThat(types[6].getCategory()).isEqualTo(DoomMapThingCategory.KEY);
        assertThat(types[7].getCategory()).isEqualTo(DoomMapThingCategory.DECORATION);
        assertThat(types[8].getCategory()).isEqualTo(DoomMapThingCategory.GAME_CONTROL);
        assertThat(DoomMapThingType.IMP.getDoomEdNum()).isEqualTo(3001);
    }

    @Test
    void given_numbersOfNoThingOfDoom_when_typed_then_unknown()
    {
        // Arrange
        DoomMapThing heretic = new DoomMapThing(new Vector2Di(0, 0), 0, 7001, 7);

        // Action
        DoomMapThingType type = heretic.getThingType();

        // Assert
        assertThat(type).isEqualTo(DoomMapThingType.UNKNOWN);
        assertThat(DoomMapThingType.of(-1)).isEqualTo(DoomMapThingType.UNKNOWN);
        assertThat(DoomMapThingType.of(0)).isEqualTo(DoomMapThingType.UNKNOWN);
        assertThat(heretic.getType()).isEqualTo(7001);
    }

    @Test
    void given_allTheTypes_when_numbered_then_noNumberIsRepeated()
    {
        // Arrange
        DoomMapThingType[] types = DoomMapThingType.values();

        // Action
        java.util.HashSet<Integer> numbers = new java.util.HashSet<Integer>();
        for ( int i = 0; i < types.length; i++ ) {
            numbers.add(types[i].getDoomEdNum());
        }

        // Assert
        assertThat(types).hasSize(124);
        assertThat(numbers).hasSize(124);
    }
}
