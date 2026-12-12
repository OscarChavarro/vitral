package vsdk.toolkit.gui.viewer.doom;

/**
A demo selected in a viewer of the WAD files of the Doom engine: the name of
its lump and the command the user selected in it (DoomViewerElementPath).
*/
public class DoomViewerDemoSelection
{
    private final String lump;
    private final int command;

    /**
    @param inLump the name of the lump of the demo, such as "DEMO1"
    @param inCommand the index of the selected command among the commands of
    the demo, or -1 when the demo is selected as a whole
    */
    public DoomViewerDemoSelection(String inLump, int inCommand)
    {
        lump = inLump;
        command = inCommand;
    }

    public String getLump()
    {
        return lump;
    }

    public int getCommand()
    {
        return command;
    }
}
