package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
The names of the patches of the walls (the PNAMES lump of the Doom engine): the number of patches, an unsigned
integer of 32 bits, and that many names of NAME_SIZE characters, a shorter one ended by null characters. Each name is
the one of a lump, in capitals or not, and the patches of the textures of TEXTURE1 and TEXTURE2 say it by its place
here (DoomPatchPlacement).
*/
public class DoomPatchNames
{
    /// The characters of each name
    public static final int NAME_SIZE = 8;

    private final ArrayList<String> names;

    /**
    No names: they are given with add
    */
    public DoomPatchNames()
    {
        names = new ArrayList<String>();
    }

    /**
    Adds the name of a patch after the others
    */
    public void add(String name)
    {
        names.add(name);
    }

    /**
    Adds the names of another table after the others
    */
    public void addAll(DoomPatchNames other)
    {
        names.addAll(other.names);
    }

    /**
    The number of patches
    */
    public int getCount()
    {
        return names.size();
    }

    /**
    The name of a patch, from its place in the table (0 to getCount() - 1)
    */
    public String getName(int patch)
    {
        return names.get(patch);
    }
}
