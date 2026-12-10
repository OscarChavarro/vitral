package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
A wall texture of the Doom engine, as TEXTURE1 and TEXTURE2 define it: a
name, a size and the patches that make it, in the order they are drawn
*/
public class DoomTextureDefinition
{
    private final String name;
    private final int width;
    private final int height;
    private final ArrayList<DoomPatchPlacement> patches;

    public DoomTextureDefinition()
    {
        this("", 0, 0, new ArrayList<DoomPatchPlacement>());
    }

    public DoomTextureDefinition(String inName, int inWidth, int inHeight, ArrayList<DoomPatchPlacement> inPatches)
    {
        name = inName;
        width = inWidth;
        height = inHeight;
        patches = new ArrayList<DoomPatchPlacement>(inPatches);
    }

    public String getName()
    {
        return name;
    }

    public int getWidth()
    {
        return width;
    }

    public int getHeight()
    {
        return height;
    }

    public ArrayList<DoomPatchPlacement> getPatches()
    {
        return patches;
    }

    /**
    The texture: the pictures of its patches (in the order of getPatches();
    an empty picture for a patch that is missing) drawn over a transparent
    texture, each one at its origin and cut to the texture
    */
    public DoomPicture compose(ArrayList<DoomPicture> pictures)
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int i = 0; i < width * height; i++ ) {
            indexes.add(0);
            opaque.add(0);
        }
        for ( int p = 0; p < patches.size() && p < pictures.size(); p++ ) {
            final DoomPicture picture = pictures.get(p);
            final DoomPatchPlacement placement = patches.get(p);
            for ( int y = 0; y < picture.getHeight(); y++ ) {
                final int ty = placement.getOriginY() + y;
                for ( int x = 0; x < picture.getWidth(); x++ ) {
                    final int tx = placement.getOriginX() + x;
                    if ( tx < 0 || tx >= width || ty < 0 || ty >= height || !picture.isOpaque(x, y) ) {
                        continue;
                    }
                    indexes.set(ty * width + tx, picture.getIndex(x, y) & 0xFF);
                    opaque.set(ty * width + tx, 1);
                }
            }
        }
        return new DoomPicture(width, height, 0, 0, indexes, opaque);
    }
}
