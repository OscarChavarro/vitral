package vsdk.toolkit.media.doom;

/**
The animations of the pictures of the Doom engine (the table animdefs of P_InitPicAnims): the flats (the liquids) and
the wall textures that change while the game is played. Each one is given by the names of its first and its last
picture; its frames are all the pictures between them in the order of the WAD, so the names between them are not here.
A WAD has only the ones of its episodes.
*/
public enum DoomPictureAnimationRange
{
    NUKAGE(true, "NUKAGE1", "NUKAGE3"),
    FWATER(true, "FWATER1", "FWATER4"),
    SWATER(true, "SWATER1", "SWATER4"),
    LAVA(true, "LAVA1", "LAVA4"),
    BLOOD(true, "BLOOD1", "BLOOD3"),
    RROCK(true, "RROCK05", "RROCK08"),
    SLIME_WATER(true, "SLIME01", "SLIME04"),
    SLIME_BROWN(true, "SLIME05", "SLIME08"),
    SLIME_ROCK(true, "SLIME09", "SLIME12"),
    BLODGR(false, "BLODGR1", "BLODGR4"),
    SLADRIP(false, "SLADRIP1", "SLADRIP3"),
    BLODRIP(false, "BLODRIP1", "BLODRIP4"),
    FIREWALL(false, "FIREWALA", "FIREWALL"),
    GSTFONT(false, "GSTFONT1", "GSTFONT3"),
    FIRELAVA(false, "FIRELAV3", "FIRELAVA"),
    FIREMAG(false, "FIREMAG1", "FIREMAG3"),
    FIREBLU(false, "FIREBLU1", "FIREBLU2"),
    ROCKRED(false, "ROCKRED1", "ROCKRED3"),
    BFALL(false, "BFALL1", "BFALL4"),
    SFALL(false, "SFALL1", "SFALL4"),
    WFALL(false, "WFALL1", "WFALL4"),
    DBRAIN(false, "DBRAIN1", "DBRAIN4");

    /** How long the engine shows each frame, in tics */
    public static final int TICS_PER_FRAME = 8;

    private final boolean flat;
    private final String firstName;
    private final String lastName;

    DoomPictureAnimationRange(boolean inFlat, String inFirstName, String inLastName)
    {
        flat = inFlat;
        firstName = inFirstName;
        lastName = inLastName;
    }

    /**
    Whether its pictures are flats or wall textures
    */
    public boolean isFlat()
    {
        return flat;
    }

    public String getFirstName()
    {
        return firstName;
    }

    public String getLastName()
    {
        return lastName;
    }
}
