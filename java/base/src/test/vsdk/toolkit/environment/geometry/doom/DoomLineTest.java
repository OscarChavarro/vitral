package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class DoomLineTest
{
    @Test
    void given_flags_when_asked_then_theBitsOfTheRecord()
    {
        // Arrange: a secret door of two sides
        DoomLine line = new DoomLine(3, 4, 0x24, 1, 0, 0, 1);

        // Action / Assert
        assertThat(line.hasFlag(DoomLineFlag.TWO_SIDED)).isTrue();
        assertThat(line.hasFlag(DoomLineFlag.SECRET)).isTrue();
        assertThat(line.hasFlag(DoomLineFlag.BLOCKS)).isFalse();
        assertThat(line.getFlags()).isEqualTo(DoomLineFlag.TWO_SIDED.getMask() | DoomLineFlag.SECRET.getMask());
    }

    @Test
    void given_flag_when_asked_then_itsBit()
    {
        // Action / Assert
        assertThat(DoomLineFlag.BLOCKS.getMask()).isEqualTo(1);
        assertThat(DoomLineFlag.BLOCKS_MONSTERS.getMask()).isEqualTo(2);
        assertThat(DoomLineFlag.TWO_SIDED.getMask()).isEqualTo(4);
        assertThat(DoomLineFlag.UPPER_TEXTURE_UNPEGGED.getMask()).isEqualTo(8);
        assertThat(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask()).isEqualTo(16);
        assertThat(DoomLineFlag.SECRET.getMask()).isEqualTo(32);
    }

    @Test
    void given_lineOfOneSide_when_asked_then_onlyTheFrontOne()
    {
        // Arrange
        DoomLine line = new DoomLine(0, 1, 1, 0, 0, 7, DoomLineSideIndex.NO_SIDE.getIndex());

        // Action / Assert
        assertThat(line.hasFrontSide()).isTrue();
        assertThat(line.hasSide(0)).isTrue();
        assertThat(line.hasBackSide()).isFalse();
        assertThat(line.hasSide(1)).isFalse();
        assertThat(line.getBackSide()).isEqualTo(-1);
        assertThat(new DoomLine().hasFrontSide()).isFalse();
    }
}
