package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import vsdk.toolkit.media.palette.RGBColorPalette;

/**
The images a map of the Doom engine shows: the palette, the wall textures
and the flats its sides and sectors name, and its sky texture. Names are
looked for without case, as the engine does; the name of no texture ("-")
and a texture or a flat that the WAD has not give an empty picture.

It also has the animations of those textures and flats, with the pictures of
all their frames, also those that the map does not name.
*/
public class DoomMapMedia
{
    /// OWN: part of this object; released with it.
    private final RGBColorPalette palette;
    private final ArrayList<String> textureNames;
    private final ArrayList<DoomPicture> textures;
    private final ArrayList<String> flatNames;
    private final ArrayList<DoomPicture> flats;
    private final DoomPicture sky;
    private final DoomPicture none;
    private final ArrayList<DoomPictureAnimation> animations;

    /// OWN: `inPalette`: ownership passes to this object; released with it.
    public DoomMapMedia(RGBColorPalette inPalette, ArrayList<String> inTextureNames,
                        ArrayList<DoomPicture> inTextures, ArrayList<String> inFlatNames,
                        ArrayList<DoomPicture> inFlats, DoomPicture inSky)
    {
        this(inPalette, inTextureNames, inTextures, inFlatNames, inFlats, inSky,
            new ArrayList<DoomPictureAnimation>());
    }

    /**
    The same, with the animations of its pictures
    */
    /// OWN: `inPalette`: ownership passes to this object; released with it.
    public DoomMapMedia(RGBColorPalette inPalette, ArrayList<String> inTextureNames,
                        ArrayList<DoomPicture> inTextures, ArrayList<String> inFlatNames,
                        ArrayList<DoomPicture> inFlats, DoomPicture inSky,
                        ArrayList<DoomPictureAnimation> inAnimations)
    {
        palette = inPalette;
        textureNames = new ArrayList<String>(inTextureNames);
        textures = new ArrayList<DoomPicture>(inTextures);
        flatNames = new ArrayList<String>(inFlatNames);
        flats = new ArrayList<DoomPicture>(inFlats);
        sky = inSky;
        none = new DoomPicture();
        animations = new ArrayList<DoomPictureAnimation>(inAnimations);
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

    public ArrayList<DoomPictureAnimation> getAnimations()
    {
        return animations;
    }

    /**
    The animation of a flat or of a wall texture, or null when it does not change
    */
    /// BORROW (return): animation inside this object, or null; valid while it lives.
    public DoomPictureAnimation findAnimation(String name, boolean flat)
    {
        for ( int i = 0; i < animations.size(); i++ ) {
            if ( animations.get(i).isFlat() == flat && animations.get(i).indexOf(name) >= 0 ) {
                return animations.get(i);
            }
        }
        return null;
    }
}
