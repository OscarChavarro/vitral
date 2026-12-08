package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;

/**
Options of `WrlSceneExporter` and of the text it gives to `WriterWrl`.
*/
public class WrlExportConfiguration {
    private int significantDigits;

    private boolean zUpToYUp;

    private boolean omittingDefaults;

    private String title;

    private ArrayList<String> info;

    private ArrayList<String> navigationTypes;

    private boolean headlight;

    /**
    Shortest numbers, Z up scenes written Y up, defaults omitted, no
    WorldInfo and no NavigationInfo
    */
    public WrlExportConfiguration()
    {
        this.significantDigits = 0;
        this.zUpToYUp = true;
        this.omittingDefaults = true;
        this.title = new String();
        this.info = new ArrayList<String>();
        this.navigationTypes = new ArrayList<String>();
        this.headlight = true;
        
    }

    /**
    0 for the shortest text that reads back as the same number, else 1 to 17
    */
    public int getSignificantDigits()
    {
        return significantDigits;
    }

    public void setSignificantDigits(int digits)
    {
        significantDigits = digits;
    }

    /**
    True to write a VITRAL scene (Z up) as VRML expects it (Y up): the
    inverse of the rotation that `WrlSceneImporter` applies
    */
    public boolean isZUpToYUp()
    {
        return zUpToYUp;
    }

    public void setZUpToYUp(boolean convert)
    {
        zUpToYUp = convert;
    }

    /**
    True to leave out the fields whose value is their default
    */
    public boolean isOmittingDefaults()
    {
        return omittingDefaults;
    }

    public void setOmittingDefaults(boolean omitting)
    {
        omittingDefaults = omitting;
    }

    /**
    WorldInfo is written when the title or the info is not empty
    */
    public String getTitle()
    {
        return title;
    }

    public void setTitle(String text)
    {
        title = text;
    }

    public ArrayList<String> getInfo()
    {
        return info;
    }

    public void setInfo(ArrayList<String> lines)
    {
        info = new ArrayList<String>(lines);
    }

    /**
    NavigationInfo is written when its types are not empty
    */
    public ArrayList<String> getNavigationTypes()
    {
        return navigationTypes;
    }

    public void setNavigationTypes(ArrayList<String> types)
    {
        navigationTypes = new ArrayList<String>(types);
    }

    public boolean isHeadlight()
    {
        return headlight;
    }

    public void setHeadlight(boolean on)
    {
        headlight = on;
    }
}
