package interiors.acoustics;

/**
What of an environment enters in the acoustic model.

@param walls whether the walls have their two sides. Without the outer one, as in the models of [FUNK1998], a cell
behind a wall has the wall and what is after it
@param furniture whether the pieces of furniture that sound are there, each one as a box
*/
public record AcousticSettings(boolean walls, boolean furniture)
{
    /** @param walls null for only what looks to inner air; `furniture`, null for having it */
    public static AcousticSettings of(Boolean walls, Boolean furniture)
    {
        return new AcousticSettings(walls != null && walls, furniture == null || furniture);
    }
}
