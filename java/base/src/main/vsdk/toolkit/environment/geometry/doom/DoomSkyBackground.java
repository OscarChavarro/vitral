package vsdk.toolkit.environment.geometry.doom;

/**
The sky of a map. Floors and ceilings whose flat is `flat` show the sky
instead of a flat, and the sky shows `texture`. The sky is not in the map
lumps: the rules of each game choose it (<game>/environment/geometry/doom).
*/
public class DoomSkyBackground
{
    private final String flat;
    private final String texture;

    public DoomSkyBackground()
    {
        this("", "");
    }

    public DoomSkyBackground(String inFlat, String inTexture)
    {
        flat = inFlat;
        texture = inTexture;
    }

    public String getFlat()
    {
        return flat;
    }

    public String getTexture()
    {
        return texture;
    }
}
