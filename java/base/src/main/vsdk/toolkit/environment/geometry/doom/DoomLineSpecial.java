package vsdk.toolkit.environment.geometry.doom;

/**
The specials of a record of the LINEDEFS lump (DoomLine.getSpecial) that change how the line is drawn without any action
of the player. The other ones (doors, lifts, exits...) are kept in the number, and each game gives them a meaning.
*/
public enum DoomLineSpecial
{
    /** The textures of its front side move one texel to the left in each tic */
    SCROLL_FRONT_SIDE(48);

    private final int number;

    DoomLineSpecial(int inNumber)
    {
        number = inNumber;
    }

    /**
    The number of the special in the line
    */
    public int getNumber()
    {
        return number;
    }

    /**
    Whether the special of a line is this one
    */
    public boolean isSpecial(int special)
    {
        return special == number;
    }
}
