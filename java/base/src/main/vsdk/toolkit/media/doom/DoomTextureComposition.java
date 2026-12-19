package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
A wall texture of the Doom engine seen as what makes it: its definition in
TEXTURE1 or TEXTURE2, the picture of each of its patches, in the order they
are drawn (an empty one for a patch that the WAD has not), and the texture
that they compose
*/
public class DoomTextureComposition
{
    private final String lump;
    private final int index;
    private final DoomTextureDefinition definition;
    private final ArrayList<DoomPicture> pictures;
    private final DoomPicture texture;

    /**
    @param lump the name of the lump of the definition, such as "TEXTURE1"
    @param index the place of the texture in that lump
    @param pictures the picture of each patch of the definition
    */
    public DoomTextureComposition(String lump, int index, DoomTextureDefinition definition,
                                  ArrayList<DoomPicture> pictures)
    {
        this.lump = lump;
        this.index = index;
        this.definition = definition;
        this.pictures = new ArrayList<DoomPicture>(pictures);
        texture = definition.compose(pictures);
    }

    public String getLump()
    {
        return lump;
    }

    public int getIndex()
    {
        return index;
    }

    public DoomTextureDefinition getDefinition()
    {
        return definition;
    }

    /** @return the texture, with its patches drawn */
    public DoomPicture getTexture()
    {
        return texture;
    }

    public int getPatchCount()
    {
        return pictures.size();
    }

    public DoomPatchPlacement getPlacement(int patch)
    {
        return definition.getPatches().get(patch);
    }

    /** @return the picture of a patch, empty when the WAD has not its lump */
    public DoomPicture getPatchPicture(int patch)
    {
        return pictures.get(patch);
    }
}
