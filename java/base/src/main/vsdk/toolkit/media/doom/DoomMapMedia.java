package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import vsdk.toolkit.media.RGBColorPalette;

/**
The images a map of the Doom engine shows: the palette, the wall textures
and the flats its sides and sectors name, and its sky texture. Names are
looked for without case, as the engine does; the name of no texture ("-")
and a texture or a flat that the WAD has not give an empty picture.
*/
public class DoomMapMedia
{
    private final RGBColorPalette palette;
    private final ArrayList<String> textureNames;
    private final ArrayList<DoomPicture> textures;
    private final ArrayList<String> flatNames;
    private final ArrayList<DoomPicture> flats;
    private final DoomPicture sky;
    private final DoomPicture none;

    public DoomMapMedia(RGBColorPalette inPalette, ArrayList<String> inTextureNames,
                        ArrayList<DoomPicture> inTextures, ArrayList<String> inFlatNames,
                        ArrayList<DoomPicture> inFlats, DoomPicture inSky)
    {
        palette = inPalette;
        textureNames = new ArrayList<String>(inTextureNames);
        textures = new ArrayList<DoomPicture>(inTextures);
        flatNames = new ArrayList<String>(inFlatNames);
        flats = new ArrayList<DoomPicture>(inFlats);
        sky = inSky;
        none = new DoomPicture();
    }

    private static int find(ArrayList<String> names, String name)
    {
        for ( int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(name) ) {
                return i;
            }
        }
        return -1;
    }

    public RGBColorPalette getPalette()
    {
        return palette;
    }

    public ArrayList<String> getTextureNames()
    {
        return textureNames;
    }

    public ArrayList<String> getFlatNames()
    {
        return flatNames;
    }

    public DoomPicture getTexture(String name)
    {
        final int i = find(textureNames, name);
        return i < 0 ? none : textures.get(i);
    }

    public DoomPicture getFlat(String name)
    {
        final int i = find(flatNames, name);
        return i < 0 ? none : flats.get(i);
    }

    public DoomPicture getSky()
    {
        return sky;
    }
}
